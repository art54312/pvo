package com.airdefense.pvosim

import android.app.Activity
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Typeface
import android.os.Bundle
import android.opengl.GLSurfaceView
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.view.MotionEvent
import android.view.Surface
import android.view.SurfaceHolder
import android.view.View
import android.view.WindowManager
import android.widget.Button
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import kotlin.math.abs

class MainActivity : Activity() {
    private lateinit var gl: GLSurfaceView
    private lateinit var renderer: GameRenderer
    private lateinit var sound: SoundController
    private lateinit var hud: TextView
    private lateinit var radar: TacticalRadar
    private lateinit var radarList: TextView
    private lateinit var menu: LinearLayout
    private lateinit var vehicleButton: Button
    private var vehicle = 0
    private var mode = 0
    private var night = false
    private var inGame = false
    private var expandedRadar = false
    private var lastKills = 0
    private val vehicles = arrayOf("Панцирь-СМ", "Панцирь-С1М", "С-400 Триумф", "Тор-М2", "Бук-М3")
    private val modes = arrayOf("ОБОРОНА", "ВОЛНЫ", "ПОЛИГОН")
    private val ui = Handler(Looper.getMainLooper())
    private var menuTitle: TextView? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        immersive()
        val prefs = getSharedPreferences("local_game", MODE_PRIVATE)
        sound = SoundController(this)
        vehicle = prefs.getInt("vehicle", 0).coerceIn(0, vehicles.lastIndex)
        mode = prefs.getInt("mode", 0).coerceIn(0, modes.lastIndex)
        night = prefs.getBoolean("night", false)
        val root = FrameLayout(this)
        gl = GLSurfaceView(this).apply {
            setEGLContextClientVersion(3)
            preserveEGLContextOnPause = true
            renderer = GameRenderer { status, points, fps -> ui.post { updateTelemetry(status, points, fps) } }
            setRenderer(renderer)
            renderMode = GLSurfaceView.RENDERMODE_CONTINUOUSLY
            holder.addCallback(object : SurfaceHolder.Callback {
                override fun surfaceCreated(holder: SurfaceHolder) { holder.surface.setFrameRate(120f, Surface.FRAME_RATE_COMPATIBILITY_FIXED_SOURCE) }
                override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) = Unit
                override fun surfaceDestroyed(holder: SurfaceHolder) = Unit
            })
            setOnTouchListener(object : View.OnTouchListener {
                private var x = 0f; private var y = 0f; private var moved = false
                override fun onTouch(v: View, e: MotionEvent): Boolean {
                    when (e.actionMasked) {
                        MotionEvent.ACTION_DOWN -> { x = e.x; y = e.y; moved = false; return true }
                        MotionEvent.ACTION_MOVE -> { val dx=e.x-x; val dy=e.y-y; if (abs(dx)+abs(dy)>2) moved=true; renderer.nativeDrag(dx,dy); x=e.x;y=e.y; return true }
                        MotionEvent.ACTION_UP -> { if (!moved) renderer.nativeCommand(1); return true }
                    }; return true
                }
            })
        }
        root.addView(gl, FrameLayout.LayoutParams(-1, -1))
        hud = TextView(this).apply { textSize=14f; typeface=Typeface.create("sans-serif-condensed",Typeface.BOLD); setTextColor(Color.rgb(215,232,222)); setPadding(dp(14),dp(9),dp(14),dp(9)); background=panel() }
        val header = LinearLayout(this).apply { orientation=LinearLayout.VERTICAL; addView(TextView(this@MainActivity).apply { text="ПВО  /  НОВОРОССИЙСК"; textSize=10f; letterSpacing=.16f; setTextColor(Color.rgb(150,187,168)); typeface=Typeface.DEFAULT_BOLD }); addView(hud) }
        root.addView(header, FrameLayout.LayoutParams(dp(320),-2,Gravity.TOP or Gravity.LEFT).apply { setMargins(dp(14),dp(12),0,0) })
        radar = TacticalRadar(this)
        root.addView(radar, FrameLayout.LayoutParams(dp(142),dp(142),Gravity.TOP or Gravity.RIGHT).apply { setMargins(0,dp(13),dp(16),0) })
        radar.setOnClickListener { expandedRadar=!expandedRadar; renderer.nativeCommand(2); updateRadarSize() }
        val actionCol = LinearLayout(this).apply { orientation=LinearLayout.VERTICAL; gravity=Gravity.CENTER; setPadding(dp(5),dp(5),dp(5),dp(5)); background=panel() }
        addAction(actionCol,"ЗАХВАТ",0){ renderer.nativeCommand(1); sound.targetLock() }
        addAction(actionCol,"ПУСК",1){ renderer.nativeCommand(0); sound.fire(); window.decorView.performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY) }
        addAction(actionCol,"ПРИЦЕЛ",2){ renderer.nativeCommand(3) }
        addAction(actionCol,"ПАУЗА",3){ renderer.nativeCommand(4) }
        root.addView(actionCol,FrameLayout.LayoutParams(dp(104),-2,Gravity.RIGHT or Gravity.CENTER_VERTICAL).apply { setMargins(0,0,dp(14),0) })
        val bottom = LinearLayout(this).apply { orientation=LinearLayout.HORIZONTAL; gravity=Gravity.CENTER_VERTICAL; setPadding(dp(8),dp(5),dp(8),dp(5)); background=panel() }
        addAction(bottom,"ОБЗОР / ПРИЦЕЛ",0){ renderer.nativeCommand(3) }
        addAction(bottom,"×1",0){ renderer.nativeCommand(5) }
        addAction(bottom,"ДЕНЬ / НОЧЬ",0){ night=!night; renderer.nativeNight(night); prefs.edit().putBoolean("night",night).apply() }
        addAction(bottom,"ПЕРЕЗАПУСК",0){ renderer.nativeCommand(7) }
        root.addView(bottom,FrameLayout.LayoutParams(-2,dp(47),Gravity.BOTTOM or Gravity.LEFT).apply { setMargins(dp(14),0,0,dp(13)) })
        radarList = TextView(this).apply { textSize=13f; setTextColor(Color.WHITE); setPadding(dp(14),dp(12),dp(14),dp(12)); background=panel(); visibility=View.GONE }
        root.addView(radarList,FrameLayout.LayoutParams(dp(300),dp(200),Gravity.TOP or Gravity.RIGHT).apply { setMargins(0,dp(164),dp(16),0) })
        createMenu(root,prefs)
        setContentView(root)
        renderer.nativeVehicle(vehicle); renderer.nativeMode(mode); renderer.nativeCommand(4); renderer.nativeNight(night)
    }

    private fun createMenu(root: FrameLayout, prefs: android.content.SharedPreferences) {
        menu=LinearLayout(this).apply { orientation=LinearLayout.VERTICAL; gravity=Gravity.CENTER; setPadding(dp(28),dp(24),dp(28),dp(24)); background=panel() }
        val title=TextView(this).apply { text="СИМУЛЯТОР ПВО"; textSize=30f; letterSpacing=.12f; typeface=Typeface.create("sans-serif-condensed",Typeface.BOLD); setTextColor(Color.rgb(222,236,224)); gravity=Gravity.CENTER }
        menu.addView(title,LinearLayout.LayoutParams(-1,-2)); menu.addView(TextView(this).apply { text="ТАКТИЧЕСКАЯ СИМУЛЯЦИЯ · ЧЁРНОЕ МОРЕ"; textSize=11f; letterSpacing=.08f; gravity=Gravity.CENTER; setTextColor(Color.rgb(133,174,151)) },LinearLayout.LayoutParams(-1,dp(30)))
        vehicleButton=Button(this).apply { text="КОМПЛЕКС  ·  ${vehicles[vehicle]}  ›"; isAllCaps=false; setTextColor(Color.WHITE); setBackgroundColor(Color.rgb(54,74,61)); setOnClickListener { vehicle=(vehicle+1)%vehicles.size; renderer.nativeVehicle(vehicle); text="КОМПЛЕКС  ·  ${vehicles[vehicle]}  ›"; prefs.edit().putInt("vehicle",vehicle).apply() } }
        menu.addView(vehicleButton,LinearLayout.LayoutParams(-1,dp(50)).apply { topMargin=dp(18) })
        val modeRow=LinearLayout(this).apply { orientation=LinearLayout.HORIZONTAL; gravity=Gravity.CENTER }
        modes.forEachIndexed { index,label -> val b=Button(this).apply { text=label; textSize=12f; isAllCaps=false; setTextColor(Color.WHITE); setBackgroundColor(if(mode==index) Color.rgb(83,113,86) else Color.rgb(42,54,47)); setOnClickListener { mode=index; renderer.nativeMode(mode); renderer.nativeCommand(4); prefs.edit().putInt("mode",mode).apply(); for(i in 0 until modeRow.childCount) modeRow.getChildAt(i).setBackgroundColor(if(i==mode)Color.rgb(83,113,86)else Color.rgb(42,54,47)) } }; modeRow.addView(b,LinearLayout.LayoutParams(0,dp(46),1f).apply { setMargins(dp(3),dp(9),dp(3),dp(6)) }) }
        menu.addView(modeRow)
        val start=Button(this).apply { text="НАЧАТЬ СМЕНУ"; textSize=16f; isAllCaps=false; setTextColor(Color.rgb(18,30,22)); setBackgroundColor(Color.rgb(170,201,155)); setOnClickListener { inGame=true; menu.visibility=View.GONE; renderer.nativeCommand(4); getSharedPreferences("local_game",MODE_PRIVATE).edit().putLong("last_session",System.currentTimeMillis()).apply() } }
        menu.addView(start,LinearLayout.LayoutParams(-1,dp(54)).apply { topMargin=dp(12) })
        menu.addView(TextView(this).apply { text="Перетаскивайте экран для обзора · нажмите цель или кнопку захвата"; textSize=11f; gravity=Gravity.CENTER; setTextColor(Color.rgb(150,177,159)); setPadding(0,dp(12),0,0) })
        root.addView(menu,FrameLayout.LayoutParams(dp(470),-2,Gravity.CENTER))
    }

    private fun updateTelemetry(data:String, points:String, fps:Int) {
        val p=data.split('|'); if(p.size<9) return
        hud.text="${p[0]}   ·   ${p[1]}\nСБИТО  ${p[2]}     ОЧКИ  ${p[3]}     ВОЛНА  ${p[4]}\nОБЪЕКТ  ${p[5]}%     СОПРОВОЖДЕНИЕ  ${p[6]}     ${p[7]}×\nЦЕЛЬ  ${p[8]}                              ${fps} FPS"
        radar.setPoints(points)
        radarList.text="ТАКТИЧЕСКАЯ ОБСТАНОВКА\n${if(points.isBlank()) "Нет сопровождаемых целей" else points.split(';').filter{it.isNotBlank()}.joinToString("\n") { row -> val parts=row.split(','); if(parts.size>=3) "${if(parts[2]=="2")"РАКЕТА" else "ЦЕЛЬ"}  ·  ${((parts[0].toFloatOrNull()?:0f)*100).toInt()} / ${((parts[1].toFloatOrNull()?:0f)*100).toInt()}" else "" }}"
        val k=p[2].toIntOrNull()?:0
        if(k>lastKills){ sound.explosion(); val prefs=getSharedPreferences("local_game",MODE_PRIVATE); val total=prefs.getInt("total_kills",0)+(k-lastKills); prefs.edit().putInt("total_kills",total).putInt("best_score",maxOf(prefs.getInt("best_score",0),p[3].toIntOrNull()?:0)).apply(); lastKills=k }
    }
    private fun updateRadarSize(){ radar.layoutParams=radar.layoutParams.apply { width=dp(if(expandedRadar)270 else 142);height=dp(if(expandedRadar)270 else 142) }; radarList.visibility=if(expandedRadar)View.VISIBLE else View.GONE }
    private fun addAction(parent:LinearLayout,label:String,weight:Int,action:()->Unit){ val b=Button(this).apply { text=label; textSize=11f; isAllCaps=false; minWidth=dp(68); minHeight=dp(42); setTextColor(Color.rgb(222,233,224)); setBackgroundColor(Color.rgb(55,72,60)); setOnClickListener { action() } }; parent.addView(b,LinearLayout.LayoutParams(if(parent.orientation==LinearLayout.HORIZONTAL)dp(126) else -1,dp(43)).apply { setMargins(dp(3),dp(3),dp(3),dp(3)) }) }
    private fun panel()=android.graphics.drawable.GradientDrawable().apply { setColor(Color.argb(218,16,25,21)); cornerRadius=dp(8).toFloat(); setStroke(dp(1),Color.argb(170,99,132,107)) }
    private fun dp(v:Int)= (v*resources.displayMetrics.density+.5f).toInt()
    private fun immersive(){ @Suppress("DEPRECATION") window.decorView.systemUiVisibility=(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_STABLE) }
    override fun onResume(){ super.onResume();if(::gl.isInitialized)gl.onResume();if(::sound.isInitialized)sound.resume();immersive() }
    override fun onPause(){if(::sound.isInitialized)sound.pause();if(::gl.isInitialized)gl.onPause();super.onPause()}
    override fun onDestroy(){if(::sound.isInitialized)sound.release();super.onDestroy()}
    @Deprecated("Deprecated in Java") override fun onBackPressed(){if(inGame){inGame=false;menu.visibility=View.VISIBLE;renderer.nativeCommand(4)}else super.onBackPressed()}

    private class TacticalRadar(context:Activity):View(context){
        private val p=Paint(Paint.ANTI_ALIAS_FLAG); private var dots= emptyList<Triple<Float,Float,Int>>(); private var phase=0f
        fun setPoints(raw:String){ dots=raw.split(';').mapNotNull { row -> val a=row.split(','); if(a.size<3)null else Triple(a[0].toFloatOrNull()?:0f,a[1].toFloatOrNull()?:0f,a[2].toIntOrNull()?:1) } ; invalidate() }
        override fun onDraw(c:Canvas){super.onDraw(c);val cx=width/2f;val cy=height/2f;val rad=minOf(cx,cy)-dp(5);p.style=Paint.Style.FILL;p.color=Color.argb(225,10,26,22);c.drawCircle(cx,cy,rad,p);p.style=Paint.Style.STROKE;p.strokeWidth=dp(1).toFloat();p.color=Color.rgb(61,131,103);for(q in 1..3)c.drawCircle(cx,cy,rad*q/3,p);c.drawLine(cx-rad,cy,cx+rad,cy,p);c.drawLine(cx,cy-rad,cx,cy+rad,p);p.color=Color.argb(75,99,219,155);c.drawArc(cx-rad,cy-rad,cx+rad,cy+rad,phase,36f,true,p);phase=(phase+2)%360;p.style=Paint.Style.FILL;for((x,y,type) in dots){p.color=if(type==2)Color.rgb(89,197,240)else Color.rgb(255,190,91);c.drawCircle(cx+x*rad*.85f,cy+y*rad*.85f,dp(if(type==2)4 else 4).toFloat(),p)};p.color=Color.rgb(186,224,195);c.drawCircle(cx,cy,dp(3).toFloat(),p);p.color=Color.rgb(157,192,170);p.textSize=dp(8).toFloat();p.typeface=Typeface.DEFAULT_BOLD;c.drawText("TACTICAL RADAR",dp(8).toFloat(),dp(14).toFloat(),p);postInvalidateDelayed(90)}
        private fun dp(v:Int)= (v*resources.displayMetrics.density+.5f).toInt()
    }
}
