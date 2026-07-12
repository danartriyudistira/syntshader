package com.syntetika.syntshader

import android.util.Log
import kotlin.concurrent.thread
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.net.InetSocketAddress

class RtpMidiReceiver(
    private val port: Int = 5004,
    private val onMidiBytes: (ByteArray, Int, Int, Long) -> Unit
) {
    private var socket: DatagramSocket? = null
    @Volatile private var running = false
    private var listenerThread: Thread? = null

    private val ssrc = kotlin.random.Random.nextInt()
    private val initiatorToken = kotlin.random.Random.nextInt()

    private var senderAddress: InetSocketAddress? = null
    private var sessionActive = false

    companion object {
        private const val TAG = "RtpMidiReceiver"
        private const val SIGNATURE: Short = -1 // 0xFFFF
        private const val CMD_IN: Short = 18766 // 0x4952
        private const val CMD_OK: Short = 20299 // 0x4F4B
        private const val CMD_CK: Short = 17227 // 0x434B
        private const val CMD_BY: Short = 16985 // 0x4259
        private const val PROTO_VERSION = 2
    }

    fun start() {
        if (running) return
        try {
            socket = DatagramSocket(port)
            socket!!.reuseAddress = true
            running = true
            sessionActive = false
            senderAddress = null
            listenerThread = thread(name = "RtpMidiListener") {
                val buffer = ByteArray(2048)
                while (running) {
                    try {
                        val packet = DatagramPacket(buffer, buffer.size)
                        socket!!.receive(packet)
                        handlePacket(packet)
                    } catch (e: Exception) {
                        if (running) {
                            Log.e(TAG, "Receive error", e)
                        }
                    }
                }
            }
            Log.i(TAG, "RTP-MIDI listener started on port $port")
        } catch (e: Exception) {
            Log.e(TAG, "Failed to start RTP-MIDI listener", e)
            stop()
        }
    }

    fun stop() {
        running = false
        val wasActive = sessionActive
        sessionActive = false
        try {
            if (wasActive && senderAddress != null) {
                sendControlPacket(CMD_BY, ssrc, initiatorToken, null, -1)
            }
        } catch (_: Exception) {}
        listenerThread?.interrupt()
        listenerThread = null
        try {
            socket?.close()
        } catch (_: Exception) {}
        socket = null
        Log.i(TAG, "RTP-MIDI listener stopped")
    }

    private fun handlePacket(packet: DatagramPacket) {
        val data = packet.data
        val length = packet.length
        if (length < 4) return

        val signature = ((data[0].toInt() and 0xFF) shl 8) or (data[1].toInt() and 0xFF)
        when {
            signature == -1 && length >= 16 -> {
                handleControlPacket(data, length, packet.address, packet.port)
            }
            else -> {
                handleMidiData(data, length, packet.address, packet.port)
            }
        }
    }

    private fun handleControlPacket(data: ByteArray, length: Int, address: InetAddress, port: Int) {
        val cmd = ((data[2].toInt() and 0xFF) shl 8) or (data[3].toInt() and 0xFF)
        val ssrc = ((data[8].toInt() and 0xFF) shl 24) or
                ((data[9].toInt() and 0xFF) shl 16) or
                ((data[10].toInt() and 0xFF) shl 8) or
                (data[11].toInt() and 0xFF)
        val token = ((data[12].toInt() and 0xFF) shl 24) or
                ((data[13].toInt() and 0xFF) shl 16) or
                ((data[14].toInt() and 0xFF) shl 8) or
                (data[15].toInt() and 0xFF)
        val remoteAddr = InetSocketAddress(address, port)

        when (cmd.toShort()) {
            CMD_IN -> {
                senderAddress = remoteAddr
                sendControlPacket(CMD_OK, ssrc, token, address, port)
                sessionActive = true
                Log.i(TAG, "RTP-MIDI session established with $remoteAddr")
            }
            CMD_BY -> {
                if (sessionActive) {
                    sessionActive = false
                    Log.i(TAG, "RTP-MIDI session ended by peer")
                }
            }
            CMD_CK -> {
                // keep-alive, respond to maintain session
            }
        }
    }

    private fun sendControlPacket(
        cmd: Short,
        ssrcValue: Int = ssrc,
        token: Int = initiatorToken,
        destAddress: InetAddress? = senderAddress?.address,
        destPort: Int = senderAddress?.port ?: return
    ) {
        val addr = destAddress ?: return
        val actualPort = if (destPort > 0) destPort else return

        val packet = ByteArray(24)
        packet[0] = (-1).toByte()
        packet[1] = (-1).toByte()
        packet[2] = ((cmd.toInt() shr 8) and 0xFF).toByte()
        packet[3] = (cmd.toInt() and 0xFF).toByte()
        packet[4] = 0
        packet[5] = 0
        packet[6] = 0
        packet[7] = PROTO_VERSION.toByte()

        packet[8] = ((ssrcValue shr 24) and 0xFF).toByte()
        packet[9] = ((ssrcValue shr 16) and 0xFF).toByte()
        packet[10] = ((ssrcValue shr 8) and 0xFF).toByte()
        packet[11] = (ssrcValue and 0xFF).toByte()

        packet[12] = ((token shr 24) and 0xFF).toByte()
        packet[13] = ((token shr 16) and 0xFF).toByte()
        packet[14] = ((token shr 8) and 0xFF).toByte()
        packet[15] = (token and 0xFF).toByte()

        val name = "SYNTSHADER"
        val nameBytes = name.toByteArray(Charsets.UTF_8)
        val copyLen = minOf(nameBytes.size, 8)
        for (i in 0 until copyLen) {
            packet[16 + i] = nameBytes[i]
        }

        try {
            socket?.send(DatagramPacket(packet, 24, addr, actualPort))
        } catch (e: Exception) {
            Log.e(TAG, "Failed to send control packet", e)
        }
    }

    private fun handleMidiData(data: ByteArray, length: Int, address: InetAddress, port: Int) {
        if (!sessionActive) return
        if (length < 12) return

        val header = data[0].toInt() and 0xFF
        val hasJournal = (header and 0x01) != 0
        val protocol = data[1].toInt() and 0xFF
        if (protocol != 0x61) return

        val timestamp = ((data[2].toInt() and 0xFF) shl 8) or (data[3].toInt() and 0xFF)
        val ssrcValue = ((data[4].toInt() and 0xFF) shl 24) or
                ((data[5].toInt() and 0xFF) shl 16) or
                ((data[6].toInt() and 0xFF) shl 8) or
                (data[7].toInt() and 0xFF)

        var offset = 12
        var payloadLen: Int

        if (hasJournal) {
            if (offset + 8 > length) return
            val journalLen = ((data[offset].toInt() and 0xFF) shl 8) or (data[offset + 1].toInt() and 0xFF)
            if (length - offset < journalLen) return
            payloadLen = length - offset - journalLen
            offset += journalLen
        } else {
            payloadLen = length - offset
        }

        var nanoTime = System.nanoTime()
        var deltaTimeSum = 0.0

        while (offset < payloadLen) {
            if (offset + 1 > payloadLen) break

            val (delta, newOffset) = readVarLen(data, offset)
            deltaTimeSum += delta.toDouble()
            offset = newOffset
            if (offset >= payloadLen) break

            val status = data[offset].toInt() and 0xFF
            if (status and 0x80 != 0) {
                val msgLen = midiMessageLength(status)
                if (offset + msgLen > payloadLen) break

                val msg = data.copyOfRange(offset, offset + msgLen)
                onMidiBytes(msg, 0, msgLen, nanoTime)

                nanoTime += (deltaTimeSum * 1_000_000L).toLong()
                deltaTimeSum = 0.0

                offset += msgLen
            } else {
                break
            }
        }
    }

    private fun readVarLen(data: ByteArray, startIndex: Int): Pair<Int, Int> {
        var value = 0
        var index = startIndex
        var byte: Int
        do {
            if (index >= data.size) return Pair(value, index)
            byte = data[index].toInt() and 0xFF
            value = (value shl 7) or (byte and 0x7F)
            index++
        } while (byte and 0x80 != 0 && index - startIndex < 4)
        return Pair(value, index)
    }

    private fun midiMessageLength(status: Int): Int {
        return when (status and 0xF0) {
            0x80, 0x90, 0xA0, 0xB0, 0xE0 -> 3
            0xC0, 0xD0 -> 2
            0xF0 -> {
                when (status) {
                    0xF0, 0xF2 -> 2
                    0xF1, 0xF3 -> 2
                    0xF4 -> 1
                    0xF5 -> 1
                    0xF6 -> 1
                    0xF7 -> 1
                    0xF8 -> 1
                    0xF9 -> 1
                    0xFA -> 1
                    0xFB -> 1
                    0xFC -> 1
                    0xFD -> 1
                    0xFE -> 1
                    0xFF -> 1
                    else -> 1
                }
            }
            else -> 0
        }
    }
}
