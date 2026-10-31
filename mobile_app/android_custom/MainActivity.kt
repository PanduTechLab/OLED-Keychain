package com.pandutechlab.robo_keychain_app

import android.graphics.Bitmap
import android.media.MediaMetadataRetriever
import android.os.Build
import io.flutter.embedding.android.FlutterActivity
import io.flutter.embedding.engine.FlutterEngine
import io.flutter.plugin.common.MethodChannel
import java.io.ByteArrayOutputStream
import java.io.File

class MainActivity: FlutterActivity() {
    private val CHANNEL = "com.pandutechlab.oledkeychain/video"

    override fun configureFlutterEngine(flutterEngine: FlutterEngine) {
        super.configureFlutterEngine(flutterEngine)
        MethodChannel(flutterEngine.dartExecutor.binaryMessenger, CHANNEL).setMethodCallHandler { call, result ->
            if (call.method == "extractFrames") {
                val path = call.argument<String>("path")
                val fps = call.argument<Int>("fps") ?: 12
                val maxSec = call.argument<Int>("maxSec") ?: 30

                if (path == null || !File(path).exists()) {
                    result.error("FILE_NOT_FOUND", "Video file does not exist", null)
                    return@setMethodCallHandler
                }

                Thread {
                    val retriever = MediaMetadataRetriever()
                    try {
                        retriever.setDataSource(path)
                        val durationStr = retriever.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)
                        val totalDurationMs = durationStr?.toLongOrNull() ?: 0L
                        val maxDurationMs = maxSec.toLong() * 1000L
                        val durationMs = Math.min(totalDurationMs, maxDurationMs)

                        val intervalMs = Math.max(40L, (1000L / fps))
                        val frameList = ArrayList<ByteArray>()

                        var currentMs = 0L
                        while (currentMs < durationMs) {
                            val timeUs = currentMs * 1000L
                            val bmp: Bitmap? = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O_MR1) {
                                retriever.getScaledFrameAtTime(timeUs, MediaMetadataRetriever.OPTION_CLOSEST_SYNC, 128, 64)
                            } else {
                                val raw = retriever.getFrameAtTime(timeUs, MediaMetadataRetriever.OPTION_CLOSEST_SYNC)
                                raw?.let { Bitmap.createScaledBitmap(it, 128, 64, true) }
                            }

                            if (bmp != null) {
                                val stream = ByteArrayOutputStream()
                                bmp.compress(Bitmap.CompressFormat.PNG, 80, stream)
                                frameList.add(stream.toByteArray())
                            }
                            currentMs += intervalMs
                        }

                        runOnUiThread {
                            result.success(frameList)
                        }
                    } catch (e: Exception) {
                        runOnUiThread {
                            result.error("EXTRACT_ERROR", e.localizedMessage, null)
                        }
                    } finally {
                        try {
                            retriever.release()
                        } catch (ignored: Exception) {}
                    }
                }.start()
            } else {
                result.notImplemented()
            }
        }
    }
}
