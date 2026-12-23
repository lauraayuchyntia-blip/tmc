package com.picori.launcher

import android.content.Context
import android.net.Uri
import android.provider.OpenableColumns
import java.io.File
import java.io.FileOutputStream
import java.util.zip.ZipInputStream

object RomImporter {
    data class Result(val ok: Boolean, val path: String, val message: String)

    fun importFromUri(context: Context, uri: Uri, destFile: File): Result {
        val displayName = queryDisplayName(context, uri).lowercase()
        val tempFile = File(destFile.parentFile, "baserom.gba.tmp")

        return try {
            context.contentResolver.openInputStream(uri)?.use { input ->
                if (displayName.endsWith(".zip")) {
                    ZipInputStream(input).use { zis ->
                        var found = false
                        while (true) {
                            val entry = zis.nextEntry ?: break
                            if (!entry.isDirectory && entry.name.lowercase().endsWith(".gba")) {
                                FileOutputStream(tempFile).use { out ->
                                    zis.copyTo(out, bufferSize = 65536)
                                }
                                found = true
                                break
                            }
                        }
                        if (!found) {
                            return Result(false, "", "No .gba file found inside ZIP")
                        }
                    }
                } else {
                    FileOutputStream(tempFile).use { out ->
                        input.copyTo(out, bufferSize = 65536)
                    }
                }
            } ?: return Result(false, "", "Failed to open selected file")

            if (tempFile.length() < 1024L * 1024L) {
                tempFile.delete()
                return Result(false, "", "Selected file is too small to be a GBA ROM")
            }

            if (destFile.exists()) destFile.delete()
            if (!tempFile.renameTo(destFile)) {
                tempFile.copyTo(destFile, overwrite = true)
                tempFile.delete()
            }
            Result(true, destFile.absolutePath, "ROM imported")
        } catch (e: Exception) {
            tempFile.delete()
            Result(false, "", e.message ?: "ROM import error")
        }
    }

    private fun queryDisplayName(context: Context, uri: Uri): String {
        context.contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { c ->
            if (c.moveToFirst()) {
                val idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME)
                if (idx >= 0) return c.getString(idx) ?: ""
            }
        }
        return uri.lastPathSegment ?: ""
    }
}
