package com.syntetika.syntshader

import android.content.Context
import android.media.midi.MidiDevice
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiInputPort
import android.media.midi.MidiManager
import android.media.midi.MidiReceiver
import android.os.Handler
import android.os.Looper
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.EventChannel
import io.flutter.plugin.common.MethodCall
import io.flutter.plugin.common.MethodChannel

class MainActivity : FlutterActivity() {
    private val MIDI_CONTROL_CHANNEL = "com.syntetika.syntshader/midi_control"
    private val MIDI_EVENT_CHANNEL = "com.syntetika.syntshader/midi_events"

    private var midiManager: MidiManager? = null
    private val openedDevices = mutableMapOf<Int, MidiDevice>()
    private val dispatchers = mutableMapOf<Int, MutableList<MidiEventDispatcher>>()
    private var eventSink: EventChannel.EventSink? = null
    private val mainHandler = Handler(Looper.getMainLooper())

    private var clockCount = 0
    private var clockTimer = 0L

    private var rtpMidiReceiver: RtpMidiReceiver? = null
    private val networkMidiDispatcher = MidiEventDispatcher()
    private var rtpActive = false

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)

        midiManager = getSystemService(Context.MIDI_SERVICE) as MidiManager

        midiManager?.registerDeviceCallback(
            object : MidiManager.DeviceCallback() {
                override fun onDeviceAdded(device: MidiDeviceInfo) {
                    sendDeviceEvent("deviceAdded", device)
                }

                override fun onDeviceRemoved(device: MidiDeviceInfo) {
                    sendDeviceEvent("deviceRemoved", device)
                }
            },
            mainHandler
        )

        MethodChannel(flutterEngine.dartExecutor.binaryMessenger, MIDI_CONTROL_CHANNEL)
            .setMethodCallHandler { call, result ->
                handleMethodCall(call, result)
            }

        EventChannel(flutterEngine.dartExecutor.binaryMessenger, MIDI_EVENT_CHANNEL)
            .setStreamHandler(
                object : EventChannel.StreamHandler {
                    override fun onListen(arguments: Any?, events: EventChannel.EventSink) {
                        eventSink = events
                        openAllDevices()
                    }

                    override fun onCancel(arguments: Any?) {
                        eventSink = null
                        closeAllDevices()
                    }
                }
            )
    }

    override fun onDestroy() {
        stopRtpMidi()
        closeAllDevices()
        super.onDestroy()
    }

    private fun openAllDevices() {
        for (device in midiManager?.devices ?: return) {
            openMidiDevice(device.id, null)
        }
        sendDeviceList()
    }

    private fun sendDeviceList() {
        mainHandler.post {
            eventSink?.success(
                mapOf(
                    "type" to "deviceList",
                    "devices" to getDeviceList()
                )
            )
        }
    }

    private fun sendDeviceEvent(type: String, device: MidiDeviceInfo) {
        mainHandler.post {
            eventSink?.success(
                mapOf(
                    "type" to type,
                    "device" to mapOf(
                        "id" to device.id,
                        "name" to (device.properties.getString("name") ?: "Unknown"),
                        "manufacturer" to (device.properties.getString("manufacturer") ?: ""),
                        "type" to device.type,
                        "inputPorts" to device.inputPortCount,
                        "outputPorts" to device.outputPortCount
                    )
                )
            )
        }

        if (type == "deviceAdded") {
            openMidiDevice(device.id, null)
        }
        sendDeviceList()
    }

    private fun getDeviceList(): List<Map<String, Any>> {
        return (midiManager?.devices?.map { device ->
            mapOf(
                "id" to device.id,
                "name" to (device.properties.getString("name") ?: "Unknown"),
                "manufacturer" to (device.properties.getString("manufacturer") ?: ""),
                "type" to device.type,
                "inputPorts" to device.inputPortCount,
                "outputPorts" to device.outputPortCount
            )
        }) ?: emptyList()
    }

    private fun openMidiDevice(deviceId: Int, result: MethodChannel.Result?) {
        val device = midiManager?.devices?.find { it.id == deviceId }
        if (device == null) {
            result?.error("NOT_FOUND", "Device $deviceId not found", null)
            return
        }
        midiManager?.openDevice(
            device,
            { midiDevice ->
                if (midiDevice != null) {
                    val dispatcher = MidiEventDispatcher()
                    val outputPort = midiDevice.openOutputPort(0)
                    outputPort?.connect(dispatcher)

                    openedDevices[deviceId] = midiDevice
                    dispatchers.getOrPut(deviceId) { mutableListOf() }.add(dispatcher)

                    result?.success(true)
                } else {
                    result?.error("OPEN_FAILED", "Failed to open device $deviceId", null)
                }
            },
            mainHandler
        )
    }

    private fun closeMidiDevice(deviceId: Int) {
        dispatchers.remove(deviceId)
        openedDevices.remove(deviceId)?.close()
    }

    private fun closeAllDevices() {
        dispatchers.values.flatten().forEach { it.onFlush() }
        dispatchers.clear()
        openedDevices.values.forEach { it.close() }
        openedDevices.clear()
    }

    private fun sendMidiNote(deviceId: Int, channel: Int, note: Int, velocity: Int, isNoteOn: Boolean) {
        val device = openedDevices[deviceId] ?: return
        if (device.info.inputPortCount == 0) return
        val inputPort = device.openInputPort(0) ?: return
        val status = if (isNoteOn) 0x90 or (channel and 0x0F) else 0x80 or (channel and 0x0F)
        val bytes = byteArrayOf(status.toByte(), (note and 0x7F).toByte(), (velocity and 0x7F).toByte())
        inputPort.send(bytes, 0, bytes.size)
    }

    private fun sendMidiCC(deviceId: Int, channel: Int, controller: Int, value: Int) {
        val device = openedDevices[deviceId] ?: return
        if (device.info.inputPortCount == 0) return
        val inputPort = device.openInputPort(0) ?: return
        val status = 0xB0 or (channel and 0x0F)
        val bytes = byteArrayOf(status.toByte(), (controller and 0x7F).toByte(), (value and 0x7F).toByte())
        inputPort.send(bytes, 0, bytes.size)
    }

    private fun startRtpMidi(port: Int) {
        if (rtpActive) return
        rtpMidiReceiver = RtpMidiReceiver(port) { bytes, offset, count, _ ->
            networkMidiDispatcher.onSend(bytes, offset, count, System.nanoTime())
        }
        rtpMidiReceiver?.start()
        rtpActive = true
    }

    private fun stopRtpMidi() {
        rtpMidiReceiver?.stop()
        rtpMidiReceiver = null
        rtpActive = false
    }

    private fun handleMethodCall(call: MethodCall, result: MethodChannel.Result) {
        when (call.method) {
            "getDevices" -> result.success(getDeviceList())
            "openDevice" -> {
                val deviceId = call.argument<Int>("deviceId") ?: -1
                openMidiDevice(deviceId, result)
            }
            "closeDevice" -> {
                val deviceId = call.argument<Int>("deviceId") ?: -1
                closeMidiDevice(deviceId)
                result.success(null)
            }
            "openAllDevices" -> {
                openAllDevices()
                result.success(true)
            }
            "sendNoteOn" -> {
                val deviceId = call.argument<Int>("deviceId") ?: -1
                val channel = call.argument<Int>("channel") ?: 0
                val note = call.argument<Int>("note") ?: 60
                val velocity = call.argument<Int>("velocity") ?: 100
                sendMidiNote(deviceId, channel, note, velocity, true)
                result.success(null)
            }
            "sendNoteOff" -> {
                val deviceId = call.argument<Int>("deviceId") ?: -1
                val channel = call.argument<Int>("channel") ?: 0
                val note = call.argument<Int>("note") ?: 60
                sendMidiNote(deviceId, channel, note, 0, false)
                result.success(null)
            }
            "sendCC" -> {
                val deviceId = call.argument<Int>("deviceId") ?: -1
                val channel = call.argument<Int>("channel") ?: 0
                val controller = call.argument<Int>("controller") ?: 1
                val value = call.argument<Int>("value") ?: 0
                sendMidiCC(deviceId, channel, controller, value)
                result.success(null)
            }
            "startRtpMidi" -> {
                val port = call.argument<Int>("port") ?: 5004
                startRtpMidi(port)
                result.success(true)
            }
            "stopRtpMidi" -> {
                stopRtpMidi()
                result.success(true)
            }
            "isRtpActive" -> result.success(rtpActive)
            else -> result.notImplemented()
        }
    }

    inner class MidiEventDispatcher : MidiReceiver() {
        override fun onSend(msg: ByteArray, offset: Int, count: Int, timestamp: Long) {
            val map = mapOf(
                "deviceId" to 0,
                "data" to msg.copyOfRange(offset, offset + count).toList(),
                "timestamp" to timestamp
            )
            mainHandler.post {
                eventSink?.success(
                    mapOf(
                        "type" to "midiData",
                        "data" to map
                    )
                )
            }
        }
    }
}
