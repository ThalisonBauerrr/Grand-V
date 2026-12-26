package com.grandv.androidprobe

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.webkit.*
import android.widget.*
import java.net.*
import java.util.UUID
import kotlin.concurrent.thread

class MainActivity : Activity() {
    @Volatile private var server: ServerSocket? = null
    private var browser: WebView? = null

    private fun openBrowser(url: String) {
        try {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)).addCategory(Intent.CATEGORY_BROWSABLE))
        } catch (_: android.content.ActivityNotFoundException) {
            Toast.makeText(this, "Instale um navegador para continuar.", Toast.LENGTH_LONG).show()
        }
    }

    @Suppress("SetJavaScriptEnabled")
    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        val pad = (16 * resources.displayMetrics.density).toInt()
        val layout = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad * 2, pad, pad)
            setBackgroundColor(0xff0c0f16.toInt())
        }
        setContentView(layout)
        layout.addView(TextView(this).apply {
            text = "Grand-V Web  ·  0.3"
            textSize = 21f
            setTextColor(0xff66efcc.toInt())
        })
        val address = EditText(this).apply {
            hint = "https://… do seu launcher"
            inputType = android.text.InputType.TYPE_CLASS_TEXT or android.text.InputType.TYPE_TEXT_VARIATION_URI
            setSingleLine()
        }
        layout.addView(address)
        layout.addView(Button(this).apply {
            text = "Abrir servidor no navegador"
            setOnClickListener {
                val value = address.text.toString().trim()
                val uri = runCatching { URI(value) }.getOrNull()
                if (uri == null || !uri.scheme.equals("https", true) || uri.host.isNullOrBlank() || uri.rawUserInfo != null) {
                    address.error = "Informe o link HTTPS do launcher"
                } else openBrowser(uri.toASCIIString())
            }
        })
        val test = Button(this).apply {
            text = "Testar no navegador"
            isEnabled = false
        }
        layout.addView(test)
        val view = WebView(this).apply {
            settings.javaScriptEnabled = true
            settings.allowFileAccess = false
            settings.allowContentAccess = false
            webViewClient = object : WebViewClient() {
                override fun shouldOverrideUrlLoading(view: WebView, request: WebResourceRequest) = true
            }
        }
        browser = view
        layout.addView(view, LinearLayout.LayoutParams(-1,0,1f))
        thread {
            try {
                val page = assets.open("probe.html").use { it.readBytes() }
                val path = "/" + UUID.randomUUID().toString()
                ServerSocket(0, 4, InetAddress.getByName("127.0.0.1")).use { socket ->
                    server = socket
                    if (isDestroyed || isFinishing) return@thread
                    val url = "http://127.0.0.1:" + socket.localPort + path
                    runOnUiThread {
                        if (!isDestroyed && !isFinishing) {
                            test.isEnabled = true
                            test.setOnClickListener { openBrowser(url) }
                            view.loadUrl(url)
                        }
                    }
                    while (!socket.isClosed) {
                        socket.accept().use { client ->
                            try {
                                client.soTimeout = 2000
                                val input = client.getInputStream()
                                val header = StringBuilder()
                                while (header.length < 8192 && !header.endsWith("\r\n\r\n")) {
                                    val c = input.read()
                                    if (c == -1) break
                                    header.append(c.toChar())
                                }
                                val valid = header.startsWith("GET $path HTTP/1.") && header.endsWith("\r\n\r\n")
                                val out = client.getOutputStream()
                                val response = if (valid) listOf(
                                    "HTTP/1.1 200 OK", "Content-Type: text/html; charset=utf-8",
                                    "Content-Length: " + page.size, "Cache-Control: no-store",
                                    "Cross-Origin-Opener-Policy: same-origin",
                                    "Cross-Origin-Embedder-Policy: require-corp",
                                    "Cross-Origin-Resource-Policy: same-origin",
                                    "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'unsafe-inline'; worker-src blob:; frame-ancestors 'none'",
                                    "Connection: close"
                                ).joinToString("\r\n") else "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close"
                                out.write((response + "\r\n\r\n").toByteArray())
                                if (valid) out.write(page)
                                out.flush()
                            } catch (_: java.io.IOException) { /* Client disconnected */ }
                        }
                    }
                }
            } catch (e: java.io.IOException) {
                runOnUiThread { if (!isDestroyed) test.text = "Teste indisponível: " + e.message }
            }
        }
    }

    override fun onDestroy() {
        server?.close()
        browser?.destroy()
        super.onDestroy()
    }
}