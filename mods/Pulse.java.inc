    // Внутри Main: используем существующие обработчики, не меняя их видимость.
    private boolean pulseOn;
    private Pulse pulse;
    // Сессия поездки живёт в Activity, а не в пересоздаваемой теме.
    private final PulseTrip pulseTrip=new PulseTrip();
    private boolean pulseGpsSpeed;
    private final Obd.Listener pulseTripListener=this::pulseRecord;
    private final java.util.HashMap<String,Integer> pulseLevels=new java.util.HashMap<>();
    private void pulseRecord(){
        if(!pulseOn)return;
        float ob=obdKmh();
        if(!Float.isNaN(ob))pulseTrip.sample(Obd.SPEED.at,ob,true);
        else if(pulseGpsSpeed&&lastOk&&SystemClock.elapsedRealtime()-lastFix<5000)
            pulseTrip.sample(lastFix,lastKmh,false);
    }
    private int pulseInt(String key,int fallback,int min,int max){
        try{int n=prefs.getInt(key,fallback);return n>=min&&n<=max?n:fallback;}
        catch(ClassCastException bad){return fallback;}
    }
    private boolean pulseBool(String key,boolean fallback){
        try{return prefs.getBoolean(key,fallback);}catch(ClassCastException bad){return fallback;}
    }
    private final String[] pulseStyles = {"Графит","Техно","Сканди","Сияние","Спорт"};
    private final String[] pulseGauges = {"Двойная","Авиационная","Сегментная","Градиентная","Стрелочная","Классическая"};
    private final String[] pulseNames = {"АКБ","ОЖ","Расход","В час","Средний","Обороты","Скорость","Топливо","Масло","Впуск","Снаружи","Нагрузка"};
    private final String[] pulseDefaults = {"load","intake","fuel"};
    private final String[] pulseIds={"volt","coolant","cons","hour","avg","rpm","speed","fuel","oilt","intake","ambient","load"};
    private static final String CUSTOM_REPO = "https://github.com/SlamTGK/StradaOS-Custom";

    private void addCustomAbout(LinearLayout body) {
        LinearLayout custom = section(body, "StradaOS Custom Preview");
        row(custom, "Версия Custom", "Strada Pulse · "+(getPackageName().endsWith(".auto")?"Auto":"Preview"), Updates.currentVersion(this), null);
        row(custom, "Репозиторий StradaOS Custom", "Закрытый репозиторий GitHub", null,
            () -> linkDialog("Репозиторий StradaOS Custom", "Войдите в аккаунт GitHub с доступом к проекту.", CUSTOM_REPO));
        row(custom, "Инструкция по установке", "Установка рядом с оригиналом и первая проверка", null,
            () -> linkDialog("Инструкция по установке", "Документация StradaOS Custom. Требуется доступ к репозиторию.",
                CUSTOM_REPO + "/blob/main/docs/installation.md"));
        row(custom, "Сообщить о проблеме в Custom", "Замечания по теме Strada Pulse и другим доработкам", null,
            () -> linkDialog("Сообщить о проблеме в Custom", "Укажите версию сборки, модель магнитолы и шаги для воспроизведения.",
                CUSTOM_REPO + "/issues"));
    }

    private String pulseLabel(String id) {
        int i = java.util.Arrays.asList(pulseIds).indexOf(id);
        return i < 0 ? id : pulseNames[i];
    }
    private void pulseSettings() { new PulseSettings().show(); }
    private final int[] pulseDay={0xfff3f5f7,0xffe1f3fe,0xfffff8e7,0xffe0f7ef,0xffe9edf4};
    private final int[] pulseNight={0xff181c23,0xff071a25,0xff1c2939,0xff202947,0xff17181c};
    private final int[] pulseDayInk={0xff354956,0xff075477,0xff76531c,0xff056451,0xff80361f};
    private final int[] pulseNightInk={0xffffb96a,0xff71ccdd,0xffffc875,0xff78d7b5,0xfff69b78};
    private int pulseBase(int style){return (LIGHT?pulseDay:pulseNight)[style];}
    private int pulseAccent(int style){return (LIGHT?pulseDayInk:pulseNightInk)[style];}
    private int pulseInk(int v){
        return v<40?(LIGHT?0xff775000:0xffffd264):v<=60?(LIGHT?0xff146244:0xff63e5a6):
            v<70?(LIGHT?0xff873e16:0xffffab63):(LIGHT?0xff912e39:0xffff828c);
    }
    private int pulseMix(int base,int tone,int strength){
        int pct=strength==0?9:strength==1?18:27;
        return Color.rgb((Color.red(base)*(100-pct)+Color.red(tone)*pct)/100,
            (Color.green(base)*(100-pct)+Color.green(tone)*pct)/100,
            (Color.blue(base)*(100-pct)+Color.blue(tone)*pct)/100);
    }
    private String pulseTime(long ms){
        return String.format(java.util.Locale.ROOT,"%02d:%02d:%02d",ms/3600000,ms/60000%60,ms/1000%60);
    }
    private void pulseCopies(){
        new Thread(()->{
            List<java.io.File> files=new ArrayList<>();
            for(java.io.File folder:new java.io.File[]{getExternalFilesDir("obd"),new java.io.File(getFilesDir(),"obd")}){
                if(folder==null)continue;
                java.io.File[] items=folder.listFiles((dir,name)->name.matches("pre-clear-[0-9]{8}-[0-9]{6}-[0-9-]+\\.txt"));
                if(items!=null)java.util.Collections.addAll(files,items);
            }
            java.util.Collections.sort(files,(a,b)->b.getName().compareTo(a.getName()));
            String[] names=new String[files.size()];
            for(int i=0;i<names.length;i++)names[i]=files.get(i).getName().substring(10,25);
            h.post(()->{
                if(!resumed||isFinishing())return;
                if(names.length==0){toast("Копий пока нет");return;}
                new android.app.AlertDialog.Builder(Main.this).setTitle("Данные перед попыткой сброса")
                    .setItems(names,(d,n)->pulseReadCopy(files.get(n))).show();
            });
        }).start();
    }
    private void pulseReadCopy(java.io.File file){
        new Thread(()->{
            StringBuilder report=new StringBuilder();
            try(java.io.BufferedReader reader=new java.io.BufferedReader(new java.io.InputStreamReader(new java.io.FileInputStream(file),"UTF-8"))){
                String line;
                while(report.length()<32768&&(line=reader.readLine())!=null)report.append(line).append('\n');
            }catch(java.io.IOException error){report.setLength(0);report.append("Не удалось прочитать копию");}
            String text=report.toString().replace("antes del borrado","до сброса").replace("hora local","местное время")
                .replace("Confirmados:","Подтверждённые:").replace("Pendientes:","Ожидающие:")
                .replace("sin respuesta","нет ответа").replace("sin datos","нет данных").replace("Freeze frame:","Стоп-кадр:");
            h.post(()->{if(resumed&&!isFinishing())new android.app.AlertDialog.Builder(Main.this)
                .setTitle("Копия диагностики").setMessage(text).setPositiveButton("Закрыть",null).show();});
        }).start();
    }
    private String pulseSummary(){
        long now=SystemClock.elapsedRealtime();
        boolean obd=Obd.running()&&Obd.status==Obd.LIVE&&Obd.SPEED.has()&&now-Obd.SPEED.at<3000;
        boolean gps=lastOk&&pulseGpsSpeed&&now-lastFix<5000;
        String o=obd?Math.round(Obd.SPEED.value)+" км/ч · "+(now-Obd.SPEED.at)+" мс":"—";
        String g=gps?Math.round(lastKmh)+" км/ч · "+(now-lastFix)+" мс":"—";
        return "СВЕРКА   ·   ЭБУ "+o+"     GPS "+g+
            "\nПоправка Pulse: "+pulseInt("pulse_obd_offset",0,-15,15)+" км/ч    ·    "+
            (obd&&gps?"ЭБУ − GPS: "+Math.round(Obd.SPEED.value-lastKmh)+" км/ч":"Нужны оба источника")+
            "\n\nПРОГРЕВ   ·   ОЖ "+ObdBar.value("coolant")+" "+ObdBar.unitOf("coolant")+
            "    АКБ "+ObdBar.value("volt")+" В    Расход "+ObdBar.value("hour")+" "+ObdBar.unitOf("hour").replace("L/h","л/ч")+
            "\n\nПОЕЗДКА   ·   "+String.format(java.util.Locale.getDefault(),"%.2f км",pulseTrip.km)+
            "    Пропуски: "+(pulseTrip.first==0?"—":pulseTrip.missing(now)+"%")+
            "\nДвижение "+pulseTime(pulseTrip.moving)+"     Стоянка "+pulseTime(pulseTrip.stopped);
    }

    private boolean orbitWide;
    private final class Pulse implements Runnable {
        final boolean orbit=pulseBool("orbit",false), instrumentsRight=pulseBool("orbit_right",false);
        final int style=pulseInt("pulse_style",0,0,4), mode=pulseInt("pulse_scale",5,0,5);
        final int layout=pulseInt("pulse_layout",0,0,3);
        final boolean amber=!orbit&&layout==1, route=!orbit&&layout==2, bigText=!orbit&&layout==3;
        final int base=orbit?(LIGHT?0xffe9eff6:0xff0b1019):amber?(LIGHT?0xfffff2da:0xff231a13):pulseBase(style);
        final int accent=orbit?(LIGHT?0xff007cc7:0xff59d9ff):amber?(LIGHT?0xff844500:0xffffba66):pulseAccent(style);
        final int secondary=amber?accent:LIGHT?0xff394955:0xffc0cbd5;
        final boolean largeMedia=bigText||pulseBool("pulse_media",false);
        final float radius=new int[]{22,10,18,24,13}[style];
        final float w=mapW, height=boardH, bottom=height-98;
        final float panelW=Math.min(w*.40f,Math.min(405,bottom*.77f)), panelX=instrumentsRight?w-panelW:0;
        final int orbitCard=LIGHT?Color.WHITE:0xff161e2b;
        TextView[] orbitNumbers=new TextView[3],orbitCaptions=new TextView[3];
        FrameLayout orbitTrip;
        boolean orbitRouting;
        void floating(View v,float r){
            v.setBackground(round(orbitCard,r));
            if(SDK>=21)v.setElevation(4*s);
        }
        void orbitButton(final boolean expand,float y){
            View button=new View(Main.this){
                final android.graphics.Paint pen=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
                protected void onDraw(android.graphics.Canvas c){
                    c.translate(getWidth()/2f,getHeight()/2f);c.scale(s,s);
                    pen.setColor(orbitText);pen.setStyle(android.graphics.Paint.Style.STROKE);
                    pen.setStrokeWidth(2.7f);pen.setStrokeCap(android.graphics.Paint.Cap.ROUND);
                    if(expand){
                        for(int i=0;i<4;i++){
                            float corner=orbitWide?4:10,edge=14-corner;
                            c.drawLine(corner,corner,edge,corner,pen);c.drawLine(corner,corner,corner,edge,pen);
                            c.rotate(90);
                        }
                    }else{
                        c.drawCircle(-2,-2,8.5f,pen);c.drawLine(4,4,11,11,pen);
                    }
                }
            };
            place(layer,button,mapX+mapW-68,y,52,52);
            floating(button,16);
            if(expand){
                button.setContentDescription(orbitWide?"Вернуть приборы":"Развернуть карту");
                button.setOnClickListener(v->{orbitWide=!orbitWide;rebuild();});
            }else{
                button.setContentDescription("Поиск адреса или навигатор");
                button.setOnClickListener(v->search.performClick());
                button.setOnLongClickListener(v->search.performLongClick());
            }
        }
        TextView orbitLimit;
        TextView orbitSource;
        final int orbitText=LIGHT?0xff101e32:0xfff5f8ff, orbitMuted=LIGHT?0xff4f637d:0xffa0afc5;
        final int orbitTrack=LIGHT?0xffcbd6e6:0xff324056, orbitMint=LIGHT?0xff008c82:0xff40ddc6;
        final int orbitDock=LIGHT?0xfff9fcff:0xff101722, orbitLine=LIGHT?0x26182f50:0x19ffffff;
        void rule(FrameLayout parent,float x,float y,float width,float high){
            View v=new View(Main.this);v.setBackgroundColor(orbitLine);
            place(parent,v,x,y,Math.max(1/s,width),Math.max(1/s,high));
        }
        final AudioManager audio=(AudioManager)getSystemService(AUDIO_SERVICE);
        final List<GradientDrawable> panels=new ArrayList<>();
        final TextView[] readingNames=new TextView[4], readings=new TextView[4], side=new TextView[3], big=new TextView[6];
        final ImageView[] readingIcons=new ImageView[4];
        static final int READING_SIZE=21;
        final String[] extra=new String[3];
        final FrameLayout layer=new FrameLayout(Main.this);
        final android.widget.SeekBar volume=new android.widget.SeekBar(Main.this);
        final GradientDrawable playBg=round(LIGHT?0xff147864:0xff55d685,26);
        TextView weekday, calendarDate;
        long dateMinute=-1;
        String lastTime="";
        String lastWeather;
        void fitLabel(TextView view,float size){
            float room=view.getLayoutParams().width-2*s;
            float measured=view.getPaint().measureText(view.getText().toString());
            if(measured>0)view.setTextSize(TypedValue.COMPLEX_UNIT_PX,
                Math.min(size*s,view.getTextSize()*room/measured));
        }
        final String unit=useMph()?"mph":"км/ч";
        FrameLayout cluster, sensorBox;
        TextView search, speed, largeSpeed, rev, trip1, trip2, bigTrip, wx, origin, fullUnit, miniRev;
        ImageView wxIcon, mute;
        Meter meter, dial, fullDial;
        int tone=0, tick, pendingTone;
        long pendingSince;
        boolean expanded;
        List<String> keys;
        String savedKeys;
        String[] detail;

        FrameLayout box(float x,float y,float width,float ht) {
            FrameLayout f=new FrameLayout(Main.this);
            GradientDrawable bg=round(orbit?orbitCard:base,orbit?16:radius);
            panels.add(bg); f.setBackground(bg); f.setClickable(true);
            place(layer,f,x,y,width,ht);
            return f;
        }
        TextView label(FrameLayout f,String txt,float x,float y,float width,float ht,float size,boolean bold) {
            TextView t=tv(txt,size/FONT,bold?TEXT:secondary,bold);
            t.setGravity(Gravity.CENTER);
            place(f,t,x,y,width,ht);
            return t;
        }
        ImageView image(FrameLayout f,String name,float x,float y,float size,int color) {
            ImageView v=icon(name,size);
            v.setColorFilter(color);
            place(f,v,x,y,size,size);
            return v;
        }
        void buildPulse() {
            if(!prefs.contains("obd_bar_items")) prefs.edit().putString("obd_bar_items","coolant,cons,volt,hour").apply();
            if(!prefs.contains("obd_bar")) prefs.edit().putBoolean("obd_bar",true).apply();
            navHud=navLaneBox=mapTagBox=navSearchBtn=topNavPill=null;
            navLaneView=null; navTurnIc=null;
            navDistTv=navStepTv=navEtaTv=speedSignTv=camBadgeTv=mapTagTv=aaBtnTv=cpSubTv=null;
            weatherBox=panelWx=null;
            speedTv=topSpeedTv=topOilTv=null;
            faroBar=null;
            if(orbit){
                mapW=w-(orbitWide?24:panelW+12);
                mapX=orbitWide||instrumentsRight?12:panelW;
                mapY=12;mapH=bottom-24;
                board.setBackgroundColor(base);
            }
            buildAaCard();
            if(orbit&&showMap&&mapCardView!=null&&SDK>=21){
                mapCardView.setBackground(round(orbitCard,23));
                mapCardView.setClipToOutline(true);
            }
            if(liveMap!=null) liveMap.setAttributionCentered(mapW*s/2,((orbit?mapH:bottom)-4)*s);
            place(board,layer,0,0,w,height);
            if(orbit){
                View strip=new View(Main.this);strip.setBackgroundColor(orbitDock);
                place(layer,strip,0,bottom,w,98);
                rule(layer,0,bottom,w,1);
                rule(layer,273,bottom+24,1,50);
            }
            header();
            controls();
            player();
            layer.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener(){
                public void onViewAttachedToWindow(View v){ h.post(Pulse.this); }
                public void onViewDetachedFromWindow(View v){ h.removeCallbacks(Pulse.this); h.removeCallbacks(volumeStep); }
            });
            if(layer.getWindowToken()!=null) h.post(this);
            refresh();
        }
        void header(){
            float width=w-32;
            FrameLayout f=orbit?box(panelX,0,panelW,bottom):box(16,14,width,56);
            if(orbit&&orbitWide)f.setVisibility(View.GONE);
            if(orbit){
                GradientDrawable glow=new GradientDrawable();
                glow.setGradientType(GradientDrawable.RADIAL_GRADIENT);
                glow.setGradientCenter(.5f,.46f);
                glow.setGradientRadius(panelW*s*.61f);
                glow.setColors(new int[]{LIGHT?0xffd7eaff:0xff162f44,base});
                f.setBackground(glow);
                rule(f,16,bottom-75,panelW-32,1);
            }
            timeTv=label(f,"",orbit?12:5,0,orbit?105:97,orbit?68:56,orbit?36:32,true);
            weekday=label(f,"",orbit?124:106,orbit?12:7,orbit?99:78,24,14,true);
            calendarDate=label(f,"",orbit?124:106,orbit?35:29,orbit?99:78,20,orbit?14:12,false);
            weekday.setGravity(Gravity.CENTER_VERTICAL);
            calendarDate.setGravity(Gravity.CENTER_VERTICAL);
            dateTv=tv("",12,TEXT,false); greetTv=tv("",12,TEXT,false);
            search=orbit?label(layer,"",mapX+mapW-138,bottom-65,126,50,14,true):label(f,"",184,9,124,38,13,true);
            search.setBackground(round(LIGHT?0x10000000:0x16ffffff,15));
            search.setOnClickListener(v->{
                openNavApp();
            });
            search.setOnLongClickListener(v->{
                pickFor("nav_app","Navegación",this::refreshNavigationButton);
                return true;
            });
            List<String> initial=ObdBar.chosen(prefs);
            int count=Math.max(1,Math.min(orbit?3:bigText?2:4,initial.size()));
            float cell=(width-490)/count, left=316;
            if(orbit){
                cell=panelW/count;left=0;search.setVisibility(View.GONE);
                orbitButton(false,bottom-147);orbitButton(true,bottom-80);
                for(int i=1;i<count;i++)rule(f,cell*i,bottom-55,1,35);
            }
            boolean wide=!orbit&&count==4&&initial.contains("cons");
            for(int i=0;i<4;i++){
                float slot=i>=count?0:cell+(wide?("cons".equals(initial.get(i))?30:-10):0);
                if(i>=count)slot=100;
                FrameLayout reading=new FrameLayout(Main.this);
                place(f,reading,left,orbit?bottom-64:1,slot,54);
                left+=slot;
                readingIcons[i]=image(reading,"speed",orbit?14:6,4,orbit?18:14,TEXT);
                TextView name=readingNames[i]=label(reading,"",orbit?38:24,3,slot-(orbit?41:28),19,orbit?15:13,false);
                name.setGravity(Gravity.CENTER_VERTICAL);
                readings[i]=label(reading,"",3,21,slot-8,33,orbit?24:READING_SIZE,true);
                reading.setOnClickListener(v->openVehiclePanel());
            }
            if(orbit)width=panelW;
            if(!orbit)for(float x:new float[]{312,width-171}){
                View line=new View(Main.this); line.setBackgroundColor(0x508091a5);
                place(f,line,x,15,Math.max(1,1/s),26);
            }
            wxIcon=image(f,"cloud",width-(orbit?165:160),18,orbit?32:20,TEXT);
            wx=label(f,"—°",width-139,0,56,56,15,true);
            wx.setOnClickListener(v->showWeatherDetail());wxIcon.setOnClickListener(v->showWeatherDetail());
            if(orbit){wx.setTextSize(TypedValue.COMPLEX_UNIT_PX,21*s);wx.setTranslationY(6*s);}
            LinearLayout status=new LinearLayout(Main.this);
            place(f,status,width-81,12,76,32);
            wifiIc=statusIcon(status,"wifi",()->openSettingsPage(Settings.ACTION_WIFI_SETTINGS,Main.this::openSystemSettings),Main.this::toggleWifi);
            btIc=statusIcon(status,"bluetooth",()->openSettingsPage(Settings.ACTION_BLUETOOTH_SETTINGS,()->openSlot(1)),()->{
                if(Obd.running()&&btState()>0&&!clwBt&&!obdAddr().startsWith("tcp:")&&!"demo".equals(obdAddr())){
                    new android.app.AlertDialog.Builder(Main.this).setTitle("Отключить Bluetooth?")
                        .setMessage("Связь с адаптером OBD-II прервётся.")
                        .setPositiveButton("Отключить",(d,which)->toggleBt()).setNegativeButton("Отмена",null).show();
                } else toggleBt();
            });
            ((View)wifiIc.getParent()).setContentDescription("Wi‑Fi");
            ((View)btIc.getParent()).setContentDescription("Bluetooth");
        }
        boolean internalNavigation(){
            return prefs.getBoolean("map_live",true)&&"internal".equals(prefs.getString("nav_app",null));
        }
        void refreshNavigationButton(){
            put(search,internalNavigation()?(Nav.active!=null?"Маршрут":"Поиск адреса"):"Навигатор");
        }
        void controls(){
            float navW=orbit?264:route?396:262;
            FrameLayout nav=box(16,84,navW,orbit?92:72);
            navHud=nav; mapTagBox=new View(Main.this);
            navTurnIc=new Nav.ManeuverView(Main.this);
            if(orbit)place(nav,navTurnIc,10,16,60,60);
            else place(nav,navTurnIc,10,14,44,44);
            navDistTv=label(nav,"",orbit?80:61,4,navW-(orbit?86:70),orbit?47:34,orbit?35:route?29:22,true);
            navStepTv=label(nav,"",orbit?80:61,orbit?51:37,navW-(orbit?86:70),29,orbit?19:route?20:16,false);
            navDistTv.setGravity(Gravity.CENTER_VERTICAL);navStepTv.setGravity(Gravity.CENTER_VERTICAL);
            nav.setOnClickListener(v->openNavMenu());
            FrameLayout lanes=box(navW+28,84,202,72);
            navLaneBox=lanes;navLaneView=new Nav.LaneStripView(Main.this);
            place(lanes,navLaneView,4,5,194,62);
            camBadgeTv=label(layer,"",navW+242,84,166,44,16,true);
            camBadgeTv.setBackground(round(base,12));
            mapState=label(layer,"",16,84,262,48,16,true);
            mapState.setBackground(round(base,14));mapState.setOnClickListener(v->{
                if(mapState.getText().toString().startsWith("ELM")){settingsSub="obd";showSettings(C_VEHICLE);}
                else if(liveMap==null||liveMap.offline()||liveMap.usingFile())showSettings(C_MAP);else fixGps();
            });
            mapState.setVisibility(View.GONE);
            if(orbit){
                nav.setTranslationX(mapX*s);nav.setTranslationY(-56*s);
                lanes.setTranslationX((mapX-navW-12)*s);lanes.setTranslationY(44*s);
                camBadgeTv.setTranslationX((mapX-navW-12)*s);camBadgeTv.setTranslationY(44*s);
                mapState.setTranslationX(mapX*s);mapState.setTranslationY(-56*s);
                floating(nav,17);floating(mapState,16);
                orbitLimit=label(layer,"",mapX+mapW-82,30,64,64,29,true);
                GradientDrawable sign=round(Color.WHITE,32);
                sign.setStroke(Math.max(2,(int)(5*s)),0xffed4048);
                orbitLimit.setBackground(sign);orbitLimit.setTextColor(Color.BLACK);
            }
            updateNavHud();
            float step=Math.min(53,(bottom-202)/6), dh=step*6+12;
            FrameLayout dock=orbit?box(6,bottom+7,265,84):box(16,bottom-16-dh,58,dh);
            if(orbit)dock.setBackgroundColor(orbitDock);
            int[] colors={0xff14815c,0xffae671c,0xff3169ba,0xffaf4564};
            for(int i=0;i<(orbit?5:6);i++){
                float size=step-4;
                View v=i<4?cardsDockItem(i,orbit?27:21,false):icon(i==4?"apps":"settings",orbit?28:21);
                if(i<4){if(!orbit)v.setBackground(round(colors[i],size/2));}
                else{
                    int p=(int)((size-21)*s/2);v.setPadding(p,p,p,p);
                    v.setOnClickListener(i==4?b->openDrawer():b->pulseSettings());
                    if(i==5)v.setOnLongClickListener(b->{openSettings();return true;});
                }
                if(orbit)place(dock,v,i==4?0:52*(i+1),16,52,52);
                else place(dock,v,(58-size)/2,8+step*i,size,size);
            }
            sensorBox=box(86,bottom-82,151,66);
            for(int i=0;i<3;i++){
                extra[i]=pulseSensor(i);
                side[i]=label(sensorBox,"",6,4+58*i,139,56,15,true);
                side[i].setSingleLine(false);side[i].setMaxLines(2);
            }
            sensorBox.setVisibility(!orbit&&pulseBool("pulse_extra",true)?View.VISIBLE:View.GONE);
            sensorBox.setOnClickListener(v->{
                expanded=!expanded;
                FrameLayout.LayoutParams p=(FrameLayout.LayoutParams)v.getLayoutParams();
                p.height=(int)((expanded?182:66)*s);p.topMargin=(int)((bottom-16)*s)-p.height;
                v.setLayoutParams(p);
            });
            sensorBox.setOnLongClickListener(v->{pulseSettings();return true;});
            meter=new Meter(false);
            if(orbit){
                if(!orbitWide){
                    place(layer,meter,panelX,56,panelW,bottom-172);
                    meter.setOnClickListener(v->showCluster());
                }
            }else{
                FrameLayout f=box(w-86,84,70,bottom-100);
                place(layer,meter,w-(mode==4?176:86),84,mode==4?160:70,bottom-100);
                f.setOnClickListener(v->showCluster());
            }
            if(orbit){
                ImageView light=image(layer,LIGHT?"dark_mode":"light_mode",w-105,bottom+24,50,orbitMuted);
                ImageView gear=image(layer,"settings",w-55,bottom+24,50,orbitMuted);
                int pad=(int)(12*s);
                light.setPadding(pad,pad,pad,pad);gear.setPadding(pad,pad,pad,pad);
                light.setContentDescription("День / ночь");gear.setContentDescription("Настройки Orbit");
                light.setOnClickListener(v->{prefs.edit().putString("theme",LIGHT?"dark":"light").apply();applyTheme();rebuild();});
                gear.setOnClickListener(v->pulseSettings());gear.setOnLongClickListener(v->{openSettings();return true;});
            }
            if(!orbit&&mode==4){
                pointerHit=new View(Main.this);place(layer,pointerHit,w-172,84,84,36);
                pointerHit.setOnClickListener(v->showCluster());
            }
            if(liveMap!=null){
                // Между подсказкой манёвра (до y=156) и раскрытой карточкой (от bottom−198).
                float rowH=Math.min(52,(bottom-198-168-10)/3);
                float zx=mapX+(pulseBool("pulse_right",false)?mapW-74:16);
                if(orbit)rowH=Math.min(51,(bottom-379)/3);
                FrameLayout zoom=orbit?box(zx,207,58,2*rowH):box(pulseBool("pulse_right",false)?w-(mode==4?246:156):86,168,58,3*rowH);
                if(orbit){floating(zoom,16);rule(zoom,12,rowH,34,1);}
                for(int i=0;i<3;i++){
                    final int n=i;
                    View v;
                    if(i==2){
                        FrameLayout center=new FrameLayout(Main.this);
                        if(orbit){place(layer,center,zx,219+2*rowH,58,rowH);floating(center,16);}
                        else place(zoom,center,0,i*rowH,58,rowH);
                        image(center,"my_location",17,(rowH-24)/2,24,orbit?accent:TEXT);
                        v=center;
                    } else v=label(zoom,i==0?"+":"−",0,i*rowH,58,rowH,27,true);
                    v.setContentDescription(i==0?"Приблизить карту":i==1?"Отдалить карту":"Вернуться к автомобилю");
                    v.setOnClickListener(b->{if(liveMap!=null){if(n==2){liveMap.follow();liveMap.autoZoom();}else liveMap.zoomBy(n==0?1:-1);}});
                }
            }
        }
        void player(){
            float width=w-32, x=width-788;
            if(orbit){width=w-386;x=width-386;playBg.setColor(orbitText);}
            FrameLayout f=orbit?box(276,bottom+7,width,84):box(16,bottom,width,84);
            if(orbit){f.setBackgroundColor(orbitDock);rule(f,x+179,20,1,44);}
            FrameLayout song=new FrameLayout(Main.this);
            place(f,song,0,0,x,84);
            playerArt=new PlayerArt(Main.this,s,asset("ic/music_note.png"));
            playerArt.setTile(0x288090a2);
            place(song,playerArt,route?7:14,route?20:12,route?44:60,route?44:60);
            int inset=route?56:86;
            trackTv=label(song,"",inset,8,x-inset-6,28,orbit?20:17,true);
            artistTv=label(song,"",inset,35,x-inset-6,23,orbit?16:13,false);
            trackTv.setGravity(Gravity.CENTER_VERTICAL);artistTv.setGravity(Gravity.CENTER_VERTICAL);
            sourceTv=tv("",12,TEXT,false);timePosTv=tv("",12,TEXT,false);
            faroBar=new Faro.Timeline(Main.this,s,Faro.track(LIGHT),accent);
            place(song,faroBar,inset-4,56,x-inset,15);
            View.OnClickListener prev=mediaClick(KeyEvent.KEYCODE_MEDIA_PREVIOUS),next=mediaClick(KeyEvent.KEYCODE_MEDIA_NEXT);
            song.setOnClickListener(v->openMusicApp());
            song.setOnLongClickListener(v->{showPlayerDiag();return true;});
            song.setOnTouchListener(new View.OnTouchListener(){
                float startX,startY;
                public boolean onTouch(View v,MotionEvent e){
                    if(e.getActionMasked()==MotionEvent.ACTION_DOWN){startX=e.getX();startY=e.getY();}
                    float dx=e.getX()-startX;
                    if(e.getActionMasked()!=MotionEvent.ACTION_UP||Math.abs(dx)<50*s||Math.abs(dx)<2*Math.abs(e.getY()-startY))return false;
                    MotionEvent cancel=MotionEvent.obtain(e);
                    cancel.setAction(MotionEvent.ACTION_CANCEL);v.onTouchEvent(cancel);cancel.recycle();
                    (dx<0?next:prev).onClick(v);return true;
                }
            });
            for(int i=0;i<3;i++){
                ImageView b=icon(new String[]{"skip_previous","play_arrow","skip_next"}[i],28);
                b.setColorFilter(i==1?base:TEXT);
                place(f,b,x+(i==0?0:i==1?48:132),largeMedia?11:17,i==1?84:48,largeMedia?62:50);
                int p=(int)((largeMedia?6:i==1?9:12)*s); b.setPadding(p,p,p,p);
                b.setOnClickListener(i==0?prev:i==2?next:mediaClick(KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE));
                if(i==1){playIc=b;b.setBackground(playBg);}
            }
            renderTrack();
            mute=new ImageView(Main.this);
            mute.setColorFilter(TEXT);
            int mutePad=(int)(6*s);
            mute.setPadding(mutePad,mutePad,mutePad,mutePad);
            place(f,mute,x+180,16,34,52);
            volume.setMax(audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC));
            volume.setContentDescription("Громкость мультимедиа");
            int volumePad=Math.max(volume.getThumbOffset(),(int)(8*s));
            volume.setPadding(volumePad,volume.getPaddingTop(),volumePad,volume.getPaddingBottom());
            place(f,volume,x+214,14,170,56);
            volume.setOnSeekBarChangeListener(new android.widget.SeekBar.OnSeekBarChangeListener(){
                public void onProgressChanged(android.widget.SeekBar b,int v,boolean user){if(user)setVolume(v);}
                public void onStartTrackingTouch(android.widget.SeekBar b){dragging=true;}
                public void onStopTrackingTouch(android.widget.SeekBar b){dragging=false;syncVolume();}
            });
            mute.setOnClickListener(v->{
                int level=volumeTarget>=0?volumeTarget:audio.getStreamVolume(AudioManager.STREAM_MUSIC);
                Integer previous=pulseLevels.get(audioRoute());
                setVolume(level>0?0:previous==null?1:Math.min(previous,volume.getMax()));
            });
            if(orbit){
                float y=56+(bottom-172)*.54f;
                speed=label(layer,"",orbitWide?w/2-60:panelX+panelW/2-100,orbitWide?12:y-73,orbitWide?120:200,orbitWide?42:120,orbitWide?32:106,true);
                speed.setIncludeFontPadding(false);
                origin=label(layer,"",orbitWide?w/2-60:panelX+panelW/2-75,orbitWide?54:y+46,orbitWide?120:150,28,16,false);
                if(orbitWide){
                    FrameLayout pill=box(w/2-68,28,136,72);
                    speed.setTranslationY(18*s);origin.setTranslationY(14*s);
                    speed.bringToFront();origin.bringToFront();
                }
                else{
                    origin.setTextColor(orbitMuted);
                    orbitSource=label(layer,"",panelX,y+73,panelW,24,14,true);
                    orbitSource.setTextColor(orbitMuted);
                }
                speed.setOnClickListener(v->showCluster());
                if(!orbitWide)image(layer,"speed",panelX+panelW/2-83,bottom-138,22,orbitMint);
                miniRev=label(layer,"",panelX+panelW/2-58,bottom-143,148,32,22,true);
                dial=new Meter(true);
                place(layer,dial,panelX+panelW*.16f,bottom-110,panelW*.68f,22);
                if(orbitWide){dial.setVisibility(View.GONE);miniRev.setVisibility(View.GONE);}
                orbitTrip=box(mapX+16,bottom-100,228,72);
                floating(orbitTrip,17);
                for(int i=0;i<3;i++){
                    orbitNumbers[i]=label(orbitTrip,"",6+i*108,5,108,36,23,true);
                    orbitCaptions[i]=label(orbitTrip,"",6+i*108,39,108,25,15,false);
                }
                orbitNumbers[0].setTextColor(accent);
                orbitTrip.setOnClickListener(v->{if(Nav.active!=null)openNavMenu();else tripDialog();});
                return;
            }
            View divider=new View(Main.this);divider.setBackgroundColor(0x708091a5);
            place(f,divider,x+386,19,Math.max(1,1/s),46);
            speed=label(f,"—",x+394,0,116,64,bigText?60:50,true);
            speed.setOnClickListener(v->showCluster());
            origin=label(f,"",x+394,59,116,21,13,false);
            miniRev=label(f,"—",x+510,12,116,34,17,true);
            dial=new Meter(true);
            place(f,dial,x+510,48,116,20);
            trip1=label(f,"",x+630,10,152,30,route?19:14,true);
            trip2=label(f,"",x+630,43,152,30,route?18:14,false);
            trip1.setOnClickListener(v->tripDialog());trip2.setOnClickListener(v->tripDialog());
        }
        TextView mapState;
        View pointerHit;
        void tripDialog(){
            PulseSettings menu=new PulseSettings();menu.tab=4;menu.show();
        }
        boolean dragging;
        int volumeTarget=-1, lastStep=-1, stepsLeft, waits, direction;
        String stepRoute;
        String audioRoute(){
            return (audio.isBluetoothA2dpOn()?"bt":audio.isWiredHeadsetOn()?"wire":"local")+":"+volume.getMax();
        }
        // Как у штатных кнопок: один шаг, затем проверка ответа магнитолы.
        final Runnable volumeStep=new Runnable(){
            public void run(){
                if(pulse!=Pulse.this || !resumed || !layer.isShown()){volumeTarget=lastStep=-1;return;}
                int current=audio.getStreamVolume(AudioManager.STREAM_MUSIC);
                if(!audioRoute().equals(stepRoute) || (lastStep>=0 && current!=lastStep && current!=lastStep+direction)){
                    volumeTarget=lastStep=-1;syncVolume();return;
                }
                if(current==lastStep && current!=volumeTarget && waits++<3){h.postDelayed(this,65);return;}
                boolean stalled=(current==lastStep || stepsLeft--<=0) && current!=volumeTarget;
                if(!stalled && current!=volumeTarget && volumeTarget>=0){
                    try {
                        lastStep=current;
                        waits=0;direction=volumeTarget>current?1:-1;
                        audio.adjustStreamVolume(AudioManager.STREAM_MUSIC,
                            volumeTarget>current?AudioManager.ADJUST_RAISE:AudioManager.ADJUST_LOWER,0);
                        h.postDelayed(this,65);
                        return;
                    } catch(SecurityException ex){stalled=true;}
                }
                volumeTarget=lastStep=-1;
                syncVolume();
                if(stalled && !dragging)toast("Магнитола не подтвердила изменение громкости");
            }
        };
        void setVolume(int v){
            boolean idle=volumeTarget<0;
            volumeTarget=v;
            stepsLeft=volume.getMax()+1;
            if(idle){
                stepRoute=audioRoute();
                int current=audio.getStreamVolume(AudioManager.STREAM_MUSIC);
                if(current>0)pulseLevels.put(stepRoute,current);
                volumeStep.run();
            }
            volume.setProgress(v);
        }
        void syncVolume(){
            int v=audio.getStreamVolume(AudioManager.STREAM_MUSIC);
            if(v>0 && volumeTarget<0)pulseLevels.put(audioRoute(),v);
            if(!dragging && volumeTarget<0)volume.setProgress(v);
            else v=volumeTarget>=0?volumeTarget:volume.getProgress();
            String action=v==0?"Восстановить звук":"Выключить звук";
            if(!TextUtils.equals(mute.getContentDescription(),action)){
                mute.setContentDescription(action);
                mute.setImageResource(v==0?android.R.drawable.ic_lock_silent_mode:android.R.drawable.ic_lock_silent_mode_off);
            }
        }
        void dashboard(){
            cluster=box(0,0,w,height);
            if(orbit&&SDK>=21)cluster.setElevation(6*s);
            panels.get(panels.size()-1).setCornerRadius(0);
            cluster.setVisibility(View.GONE);
            label(cluster,orbit?"STRADA ORBIT":"STRADA PULSE",18,14,180,46,18,true);
            label(cluster,"К карте",w-160,14,142,46,18,true).setOnClickListener(v->hideCluster());
            float d=Math.min(w*.43f,height*.67f);
            fullDial=new Meter(false,true);
            place(cluster,fullDial,(w-d)/2,(height-d)/2,d,d);
            largeSpeed=label(cluster,"",w*.29f,height/2-112,w*.42f,148,115,true);
            fullUnit=label(cluster,unit,w*.3f,height/2+35,w*.4f,32,21,false);
            rev=label(cluster,"",w*.3f,height/2+84,w*.4f,43,24,true);
            for(int i=0;i<6;i++){
                TextView v=big[i]=label(cluster,"",i<3?28:w*.73f,76+(i%3)*(height-162)/3,w*.24f,(height-192)/3,20,true);
                v.setBackground(round(LIGHT?0x10000000:0x30000000,16));v.setSingleLine(false);v.setMaxLines(2);
            }
            bigTrip=label(cluster,"",0,height-73,w,56,20,true);
        }
        void showCluster(){
            if(cluster==null){dashboard();tone=0;}
            cluster.setVisibility(View.VISIBLE);tick=0;refresh();
        }
        boolean hideCluster(){
            if(cluster==null||cluster.getVisibility()!=View.VISIBLE)return false;
            cluster.setVisibility(View.GONE);return true;
        }
        void put(TextView t,String value){if(!TextUtils.equals(t.getText(),value))t.setText(value);}
        void orbitValue(TextView target,String value,float size){
            if(TextUtils.equals(target.getText(),value))return;
            android.text.SpannableString styled=new android.text.SpannableString(value);
            int unitAt=value.indexOf(' ');
            if(unitAt>0&&!value.startsWith("⚠")&&!value.startsWith("‼")){
                styled.setSpan(new android.text.style.RelativeSizeSpan(.68f),unitAt,value.length(),33);
                styled.setSpan(new android.text.style.ForegroundColorSpan(orbitMuted),unitAt,value.length(),33);
            }
            target.setText(styled);
            target.setTextSize(TypedValue.COMPLEX_UNIT_PX,size*s);
            float measured=android.text.Layout.getDesiredWidth(styled,target.getPaint());
            float room=target.getLayoutParams().width-3*s;
            if(measured>room)target.setTextSize(TypedValue.COMPLEX_UNIT_PX,size*s*room/measured);
        }
        String value(String id){
            String v=ObdBar.value(id),u=ObdBar.unitOf(id);
            if("rpm".equals(id)&&SystemClock.elapsedRealtime()-Obd.RPM.at>3000)return "—";
            if("—".equals(v))return v;
            return v+" "+u.replace("L/100km","л/100 км").replace("L/h","л/ч").replace("rpm","об/мин");
        }
        String warned(TextView text,String id,String val){
            Obd.Sensor sensor=ObdBar.sensor(id);
            if("cons".equals(id)&&Obd.FUEL_H.dunit().equals(ObdBar.unitOf(id)))sensor=Obd.FUEL_H;
            int level=sensor==null||"—".equals(val)?Obd.OK:sensor.level;
            int color=level==Obd.CRIT?(LIGHT?0xff97001b:0xffff9292):level==Obd.WARN?(LIGHT?0xff874200:0xffffd264):TEXT;
            if(text.getCurrentTextColor()!=color)text.setTextColor(color);
            return (level==Obd.CRIT?"‼ ":level==Obd.WARN?"⚠ ":"")+val;
        }
        void bindKeys(){
            String saved=prefs.getString("obd_bar_items","");
            if(saved.equals(savedKeys))return;
            savedKeys=saved;keys=ObdBar.chosen(prefs);
            for(int i=0;i<4;i++){
                TextView text=readings[i];
                View cell=(View)text.getParent();
                if(i>=keys.size()||bigText&&i>=2||orbit&&i>=3){
                    cell.setVisibility(View.GONE);
                    continue;
                }
                String key=keys.get(i);
                TextView name=readingNames[i];
                put(name,orbit&&"coolant".equals(key)?"Антифриз":pulseLabel(key));
                fitLabel(name,orbit?15:13);
                ImageView icon=readingIcons[i];
                icon.setImageBitmap(asset("ic/"+ObdBar.icon(key)+".png"));
                icon.setColorFilter(LIGHT?0xff42637c:"coolant".equals(key)?0xff77cfc0:"volt".equals(key)?0xff8cb5e0:0xffe6ba7a);
                if(orbit){icon.setColorFilter(accent);name.setTextColor(orbitMuted);}
                cell.setOnLongClickListener(v->{
                    Obd.Sensor sensor=ObdBar.sensor(key);
                    if("cons".equals(key)&&!"—".contentEquals(text.getText())&&Obd.FUEL_H.dunit().equals(ObdBar.unitOf(key)))sensor=Obd.FUEL_H;
                    openObdChart(sensor.key);
                    return true;
                });
            }
            java.util.LinkedHashSet<String> all=new java.util.LinkedHashSet<>(keys);
            java.util.Collections.addAll(all,extra);
            java.util.Collections.addAll(all,ObdBar.KEYS);
            all.remove("rpm");all.remove("speed");
            detail=all.toArray(new String[0]);
        }
        void refresh(){
            bindKeys();
            float ob=obdKmh();
            boolean gps=pulseGpsSpeed&&lastOk&&SystemClock.elapsedRealtime()-lastFix<5000;
            float km=Float.isNaN(ob)?(gps?lastKmh:Float.NaN):ob;
            String src=Float.isNaN(km)?"":Float.isNaN(ob)?"GPS":"OBD";
            put(origin,src.isEmpty()||orbitSource!=null?unit:unit+" · "+src);
            if(orbitSource!=null){
                put(orbitSource,src.isEmpty()?"":"●  "+src);
                orbitSource.setTextColor("GPS".equals(src)?accent:orbitMint);
            }
            if(fullUnit!=null)put(fullUnit,src.isEmpty()?unit:unit+" · "+src);
            // Сохраняем ноль и плавно вводим поправку до 20 км/ч. Данные ЭБУ не меняем.
            float shown=Float.isNaN(ob)?km:km+pulseInt("pulse_obd_offset",0,-15,15)*Math.min(1f,km/20f);
            float conv=useMph()?shown*.621371f:shown;
            float corrected=Float.isNaN(ob)?speedFix(conv):conv;
            int v=Float.isNaN(km)?-1:km<2?0:Math.max(0,Math.round(corrected));
            int shade=useMph()?Math.round(corrected/.621371f):v;
            String digits=v<0?"—":Integer.toString(v);
            boolean tinted=!orbit&&v>0&&pulseBool("pulse_color",true);
            int color=!tinted?accent:pulseInk(shade);
            if(orbit){
                int limit=limitShown();
                orbitLimit.setVisibility(limit>0?View.VISIBLE:View.GONE);
                put(orbitLimit,String.valueOf(limit));
                if(limit>0&&v>limit){color=LIGHT?0xffd41f38:0xffff646b;tinted=true;}
            }
            if(color!=tone&&tinted&&tone!=0&&tone!=accent){
                long now=SystemClock.elapsedRealtime();
                if(pendingTone!=color){pendingTone=color;pendingSince=now;}
                if(now-pendingSince<240)color=tone;
            }else pendingTone=0;
            if(color!=tone){
                tone=color;
                int surface=!tinted?base:pulseMix(base,tone,pulseInt("pulse_strength",1,0,2));
                if(!orbit)for(GradientDrawable bg:panels)bg.setColor(surface);
                speed.setTextColor(tinted?tone:orbit?orbitText:TEXT);
                if(largeSpeed!=null)largeSpeed.setTextColor(tinted?tone:TEXT);
                if(SDK>=21){volume.setProgressTintList(android.content.res.ColorStateList.valueOf(orbit?accent:tone));volume.setThumbTintList(android.content.res.ColorStateList.valueOf(orbit?orbitText:tone));}
            }
            boolean hasRpm=SystemClock.elapsedRealtime()-Obd.RPM.at<=3000&&!"—".equals(ObdBar.value("rpm"));
            int rpm=hasRpm?Math.round(Obd.RPM.value):-1;
            String rpmText=(rpm<0?"—":String.valueOf(rpm))+" об/мин";
            if(orbit)orbitValue(miniRev,rpmText,22);else put(miniRev,rpmText);
            boolean full=cluster!=null&&cluster.getVisibility()==View.VISIBLE;
            if(!full){meter.set(v,rpm);dial.set(v,rpm);}
            put(speed,digits);
            boolean readingsVisible=prefs.getBoolean("obd_bar",true);
            int visible=Math.min(orbit?3:bigText?2:4,keys.size());
            for(int i=0;!full&&i<visible;i++){
                View cell=(View)readings[i].getParent();
                cell.setVisibility(readingsVisible?View.VISIBLE:View.INVISIBLE);
                if(!readingsVisible)continue;
                String k=keys.get(i), val=value(k);
                TextView reading=readings[i];
                if("cons".equals(k)&&keys.indexOf("hour")>=0&&keys.indexOf("hour")<visible&&Obd.FUEL_H.dunit().equals(ObdBar.unitOf(k)))val="—";
                val=warned(reading,k,val);
                if(!TextUtils.equals(reading.getText(),val)){
                    if(orbit)orbitValue(reading,val,24);
                    else{reading.setText(val);fitLabel(reading,bigText?28:READING_SIZE);}
                    cell.setContentDescription(pulseLabel(k)+" "+val);
                }
            }
            if(!full&&sensorBox.getVisibility()==View.VISIBLE)
                for(int i=0;i<(expanded?3:1);i++)put(side[i],pulseLabel(extra[i])+(i==0?(expanded?"  ▾":"  ▴"):"")+"\n"+warned(side[i],extra[i],value(extra[i])));
            if(full){
                fullDial.set(v,rpm);
                put(largeSpeed,digits);put(rev,rpmText);
                for(int i=0;i<6;i++)put(big[i],pulseLabel(detail[i])+"\n"+warned(big[i],detail[i],value(detail[i])));
            }
            if(tick++%4==0){
                if(!TextUtils.equals(timeTv.getText(),lastTime)){
                    lastTime=timeTv.getText().toString();
                    fitLabel(timeTv,orbit?36:32);
                }
                long minute=System.currentTimeMillis()/60000;
                if(dateMinute!=minute){
                    dateMinute=minute;
                    Date date=new Date();
                    String day=I18n.sdf("EEEE").format(date);
                    put(weekday,day.substring(0,1).toUpperCase(I18n.loc)+day.substring(1));
                    put(calendarDate,I18n.sdf("d MMM").format(date));
                    fitLabel(weekday,14);
                    fitLabel(calendarDate,12);
                }
                refreshNavigationButton();
                String note="";
                if(pulseBool("pulse_status",true)&&Nav.active==null){
                    if(liveMap==null)note="Карта отключена";
                    else if(!lastOk||SystemClock.elapsedRealtime()-lastFix>5000){
                        int st=gpsState();
                        note=st==1?"GPS · дать разрешение":st==2?"GPS выключен":"Нет сигнала GPS";
                    }else if(liveMap.offline()||liveMap.usingFile())note="Карта без сети";
                    else if(obdOn()&&Obd.status!=Obd.LIVE)note="ELM · нет связи";
                }
                put(mapState,note);mapState.setVisibility(note.isEmpty()?View.GONE:View.VISIBLE);
                syncVolume();
                Weather.Now n=prefs.getBoolean("weather_on",true)?weatherNow:null;
                put(wx,n==null?"—°":Math.round(n.temp)+"°");
                String icon=n==null?"cloud":Weather.icon(n.code,n.day);
                if(!icon.equals(lastWeather)){wxIcon.setImageBitmap(asset("ic/"+icon+".png"));lastWeather=icon;}
                Nav.Route current=Nav.active;
                boolean active=current!=null;
                String distance=active?Nav.fmtStepDist(Nav.remDistM,useMph()):String.format(java.util.Locale.getDefault(),"%.1f %s",useMph()?pulseTrip.km*.621371:pulseTrip.km,useMph()?"mi":"км");
                String clock=active?(current.offline?"≈":"")+I18n.sdf("HH:mm").format(new Date(System.currentTimeMillis()+(long)(Nav.remDurS*1000))):
                    String.format(java.util.Locale.ROOT,"%02d:%02d",pulseTrip.moving/3600000,pulseTrip.moving/60000%60);
                String a=(active?(route?"":"До цели   "):"За поездку   ")+distance;
                String b=(active?(route?"ETA  ":"Прибытие   "):"В пути   ")+clock;
                if(orbit){
                    if(active!=orbitRouting){
                        orbitRouting=active;
                        ViewGroup.LayoutParams lp=orbitTrip.getLayoutParams();
                        lp.width=Math.round((active?336:228)*s);orbitTrip.setLayoutParams(lp);
                    }
                    orbitNumbers[2].setVisibility(active?View.VISIBLE:View.GONE);
                    orbitCaptions[2].setVisibility(active?View.VISIBLE:View.GONE);
                    put(orbitCaptions[0],active?"Прибытие":"Поездка");put(orbitCaptions[1],"В пути");
                    put(orbitCaptions[2],"Осталось");
                    put(orbitNumbers[0],active?clock:distance);
                    put(orbitNumbers[1],active?Math.round(Nav.remDurS/60f)+" мин":clock);
                    if(active)put(orbitNumbers[2],distance);
                    for(TextView t:orbitNumbers)fitLabel(t,23);
                }else{
                    if(!TextUtils.equals(trip1.getText(),a)){put(trip1,a);fitLabel(trip1,route?19:14);}
                    if(!TextUtils.equals(trip2.getText(),b)){put(trip2,b);fitLabel(trip2,route?18:14);}
                }
                if(full)put(bigTrip,a+"       ·       "+b);
            }
        }
        public void run(){
            if(pulse!=this||layer.getWindowToken()==null)return;
            if(resumed&&layer.isShown()&&settingsView==null&&drawer==null)refresh();
            h.postDelayed(this,resumed?250:1000);
        }
        final class Meter extends View {
            final android.graphics.RectF rect=new android.graphics.RectF();
            final android.graphics.Path arrow=new android.graphics.Path();
            final int mint=LIGHT?0xff147864:0xff77e4c3, gold=LIGHT?0xff995800:0xffffc258;
            final int track=0x408090a3, maximum=useMph()?100:160;
            android.graphics.LinearGradient gradient;
            int gradientInk;
            final boolean small, full;
            final android.graphics.Paint p=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
            int velocity=-2,rpm=-2,ink,limit;
            Meter(boolean mini){this(mini,false);}
            Meter(boolean mini,boolean large){super(Main.this);small=mini;full=large;p.setTextAlign(android.graphics.Paint.Align.CENTER);}
            void set(int v,int r){
                if(small){v=0;r=r<0?-1:((r+199)/200)*200;}
                int next=small||full?0:limitShown();
                if(v==velocity&&ink==tone&&next==limit&&(r==rpm||full||(!small&&mode!=0)))return;
                velocity=v;rpm=r;ink=tone;limit=next;invalidate();
                if(!small&&!full&&pointerHit!=null){
                    pointerHit.setVisibility(v<0?View.GONE:View.VISIBLE);
                    pointerHit.setTranslationY(s*(bottom-150-Math.min(maximum,Math.max(0,v))*(bottom-164)/maximum));
                }
            }
            void bar(android.graphics.Canvas c,float left,float top,float right,float end,float radius,int color){
                rect.set(left,top,right,end);p.setColor(color);
                c.drawRoundRect(rect,radius,radius,p);
            }
            void number(android.graphics.Canvas c,String text,float x,float y,float size,int color,boolean bold){
                p.setTextSize(size);p.setFakeBoldText(bold);p.setColor(color);
                c.drawText(text,x,y-(p.ascent()+p.descent())/2,p);
            }
            protected void onSizeChanged(int x,int y,int oldX,int oldY){
                gradient=null;
            }
            protected void onDraw(android.graphics.Canvas c){
                c.scale(s,s);
                float H=getHeight()/s;
                if(orbit&&!full&&!small){
                    float x=panelW/2,y=H*.54f,r=Math.min(x-15,y-8);
                    rect.set(x-r,y-r,x+r,y+r);
                    p.setStyle(android.graphics.Paint.Style.STROKE);
                    p.setStrokeCap(android.graphics.Paint.Cap.ROUND);
                    p.setStrokeWidth(7);p.setColor(orbitTrack);c.drawArc(rect,150,240,false,p);
                    float sweep=240f*Math.min(maximum,Math.max(0,velocity))/maximum;
                    if(gradient==null||gradientInk!=ink){
                        gradientInk=ink;
                        gradient=new android.graphics.LinearGradient(x-.84f*r,y+.48f*r,x-.45f*r,y-.88f*r,
                            LIGHT?0xff245bdd:0xff3689ff,ink,android.graphics.Shader.TileMode.CLAMP);
                    }
                    if(sweep>0){
                        p.setColor(0x121778eb);p.setStrokeWidth(24);c.drawArc(rect,150,sweep,false,p);
                        p.setColor(0x241778eb);p.setStrokeWidth(15);c.drawArc(rect,150,sweep,false,p);
                        p.setColor(Color.WHITE);p.setShader(gradient);p.setStrokeWidth(8);
                        c.drawArc(rect,150,sweep,false,p);p.setShader(null);
                    }
                    rect.inset(r*.36f,r*.36f);p.setColor(orbitLine);p.setStrokeWidth(1.25f);
                    c.drawArc(rect,150,240,false,p);
                    p.setStrokeCap(android.graphics.Paint.Cap.BUTT);
                    p.setStyle(android.graphics.Paint.Style.FILL);
                    for(int i=0;i<=80;i++){
                        double a=Math.toRadians(150+3*i);
                        float dx=(float)Math.cos(a),dy=(float)Math.sin(a),inner=r-(i%10==0?23:15);
                        p.setStrokeWidth(i%10==0?2.5f:1.25f);p.setColor(i%10==0?orbitText:orbitMuted);
                        c.drawLine(x+(r-9)*dx,y+(r-9)*dy,x+inner*dx,y+inner*dy,p);
                        if(i%10==0&&(!useMph()||i%20==0))number(c,""+(maximum*i/80),x+r*.75f*dx,y+r*.75f*dy,16,orbitMuted,true);
                    }
                    if(velocity>=0){
                        c.save();c.rotate(150+sweep,x,y);
                        arrow.reset();arrow.moveTo(x+r+4,y-6);arrow.lineTo(x+r-26,y);arrow.lineTo(x+r+4,y+6);arrow.close();
                        p.setColor(ink);c.drawPath(arrow,p);
                        p.setColor(Color.WHITE);c.drawCircle(x+r,y,4.5f,p);c.restore();
                    }
                    return;
                }
                if(full){
                    p.setStyle(android.graphics.Paint.Style.STROKE);p.setStrokeWidth(7);
                    float d=H-28;
                    android.graphics.RectF oval=rect;oval.set(14,14,14+d,14+d);
                    p.setColor(0x508090a3);c.drawArc(oval,135,270,false,p);
                    float max=maximum;
                    if(velocity>0){p.setColor(ink);c.drawArc(oval,135,270*Math.min(1,velocity/max),false,p);}
                    p.setStyle(android.graphics.Paint.Style.FILL);
                    return;
                }
                if(small){
                    if(orbit){
                        float step=(getWidth()/s-6)/35;
                        c.save();c.skew(-.23f,0);
                        for(int i=0;i<35;i++){
                            float start=6+i*step;
                            bar(c,start,4,start+step*.69f,17,1,i*200<rpm?(i>=30?0xffff646b:orbitMint):orbitTrack);
                        }
                        c.restore();return;
                    }
                    if(rpm<0)return;
                    for(int i=0;i<35;i++)
                        bar(c,6+3*i,15-5*i/34f,8+3*i,20,0.6f,i*200<rpm?mint:track);
                    return;
                }
                drawScale(c,H);
            }
            void drawScale(android.graphics.Canvas c,float h){
                boolean dual=mode==0, tape=mode==1, pointer=mode==4;
                if(pointer)c.translate(90,0);
                int span=tape?40:maximum;
                int low=Math.max(0,Math.min(maximum-span,velocity-span/2));
                float top=dual?34:tape?43:32, end=h-top, step=(end-top)/span;
                float pos=end-(Math.min(maximum,Math.max(low,velocity))-low)*step;
                float mark=end-(limit-low)*step;
                boolean known=velocity>=0, hasLimit=limit>0;
                boolean near=known&&Math.abs(mark-pos)<30;
                if(dual){
                    number(c,unit,19,16,11,secondary,false);
                    number(c,"RPM",54,16,11,secondary,false);
                    bar(c,27,top,37,end,5,track);
                    if(known)bar(c,27,pos,37,end,5,mint);
                    float pitch=(end-top)/70;
                    for(int i=0;i<70;i++)
                        bar(c,49,end-(i+1)*pitch,60,end-(i+.32f)*pitch,1,
                            rpm<=i*100?track:i>=55?gold:mint);
                }else if(mode==2){
                    for(int i=0;i<=span;i+=5){
                        float y=end-i*step;
                        bar(c,8,y-3.6f,28,y+3.6f,4,velocity>0&&i<=velocity?mint:track);
                    }
                }else if(mode==3){
                    bar(c,12,top-6,26,end+6,7,track);
                    if(known){
                        if(gradient==null)gradient=new android.graphics.LinearGradient(0,end,0,top,
                            new int[]{0xff48dccc,0xffffca65,0xffef8067},null,android.graphics.Shader.TileMode.CLAMP);
                        if(!pulseBool("pulse_mono",false))p.setShader(gradient);
                        bar(c,12,pos-5,26,end+6,7,mint);
                        p.setShader(null);
                    }
                }else if(pointer||mode==5){
                    float x=pointer?18:6;
                    bar(c,x-1,top,x+1,end,1,track);
                    if(known)bar(c,x-2,pos,x+2,end,2,mint);
                }
                int interval=tape?5:mode==3?40:20;
                for(int i=low;i<=low+span;i++){
                    float y=end-(i-low)*step;
                    boolean major=i%interval==0;
                    if(tape||((pointer||mode==5)&&i%5==0)){
                        float x=pointer?18:10;
                        bar(c,x,y-0.8f,x+(major?16:8),y+0.8f,0,tape?MUTED:i<=velocity?mint:track);
                    }
                    if(!major&&i!=maximum)continue;
                    if(known&&!pointer&&Math.abs(y-pos)<(tape?30:21))continue;
                    if(hasLimit&&Math.abs(y-mark)<22&&!near&&!pointer)continue;
                    number(c,""+i,dual?13:47,y,dual?12:tape?16:14,secondary,false);
                }
                if(hasLimit){
                    // За пределами окна ленты и рядом с текущей скоростью лимит остаётся в шапке.
                    boolean header=near||mark<top||mark>end;
                    if(mark>=top&&mark<=end){
                        if(mode==5)bar(c,4,mark-15,66,mark+15,3,0x30ffad21);
                        bar(c,dual?26:5,mark-2,dual?39:27,mark+2,2,gold);
                    }
                    float lx=header?35:pointer?-15:dual?13:47;
                    float ly=header?(dual?h-15:11):mark;
                    if(pointer&&!header)bar(c,-31,ly-10,1,ly+10,5,base);
                    if(tape&&!header){p.setColor(gold);c.drawCircle(lx,ly,14,p);p.setColor(base);c.drawCircle(lx,ly,12,p);}
                    number(c,(tape&&header&&mark<top?"↑ ":tape&&header&&mark>end?"↓ ":"")+limit,lx,ly,header?13:dual?11:14,gold,true);
                }
                if(!known)return;
                String digits=""+velocity;
                if(pointer){
                    arrow.rewind();arrow.moveTo(18,pos-13);arrow.lineTo(30,pos+10);
                    arrow.lineTo(18,pos+6);arrow.lineTo(6,pos+10);arrow.close();
                    p.setColor(mint);c.drawPath(arrow,p);
                    bar(c,-86,pos-14,-3,pos+14,7,mint);
                    bar(c,-85,pos-13,-4,pos+13,6,base);
                    number(c,digits+" "+unit,-44,pos,14,TEXT,true);
                }else if(tape){
                    bar(c,3,pos-19,69,pos+19,8,mint);
                    bar(c,5,pos-17,67,pos+17,7,base);
                    number(c,digits,36,pos,26,mint,true);
                }else{
                    if(mode==2)bar(c,30,pos-11,66,pos+11,5,0x5564dcb1);
                    bar(c,dual?24:5,pos-1.6f,dual?40:28,pos+1.6f,2,mode==3?TEXT:mint);
                    number(c,digits,dual?12:47,pos,dual?13:17,TEXT,true);
                }
            }
        }
    }
