package com.grandv.vktest

import android.app.Activity
import android.graphics.Bitmap
import android.os.Bundle
import android.widget.*
import kotlin.concurrent.thread

class MainActivity : Activity() {
    private external fun render(pixels: IntArray): String
    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        val pad = (24 * resources.displayMetrics.density).toInt()
        val column = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad * 2, pad, pad * 2)
        }
        setContentView(ScrollView(this).apply {
            setBackgroundColor(0xff0b101b.toInt())
            addView(column)
        })
        fun label(value: String, size: Float, tint: Int) = TextView(this).apply {
            text = value
            textSize = size
            setTextColor(tint)
            setPadding(0,0,0,pad)
            column.addView(this)
        }
        val mint = 0xff66efcc.toInt()
        label("GRAND-V    /    ARM64",14f,mint)
        label("Teste nativo Vulkan",26f,-1)
        val view = ImageView(this).apply {
            adjustViewBounds = true
            contentDescription = "Cena de teste ao pôr do sol"
            column.addView(this, -1, -2)
        }
        val status = label("",17f,mint)
        status.setPadding(0,pad,0,pad)
        val retry = Button(this).apply { text = "Executar novamente" }
        column.addView(retry)
        label("Cena sintética de 640 × 360 gerada por shader. Este teste não executa o jogo nem mede FPS.",14f,0xffb3bdd0.toInt())
        retry.setOnClickListener {
            retry.isEnabled = false
            view.setImageDrawable(null)
            status.text = "Inicializando Vulkan…"
            thread {
                val result = runCatching {
                    System.loadLibrary("scene")
                    val pixels = IntArray(640 * 360)
                    val info = render(pixels)
                    check(pixels.first() == mint && pixels.last() == 0xff101122.toInt() &&
                        pixels[320] != pixels[320 + 640 * 320]) { "Pixels de controle inválidos" }
                    info to Bitmap.createBitmap(pixels,640,360,Bitmap.Config.ARGB_8888)
                }
                runOnUiThread {
                    if (!isDestroyed && !isFinishing) {
                        result.onSuccess { (info, image) ->
                            view.setImageBitmap(image)
                            status.setTextColor(mint)
                            status.text = "Renderização confirmada\n$info"
                        }.onFailure {
                            status.setTextColor(0xffff907f.toInt())
                            status.text = "Falha no teste\n" + it.message
                        }
                        retry.isEnabled = true
                    }
                }
            }
        }
        retry.performClick()
    }
}