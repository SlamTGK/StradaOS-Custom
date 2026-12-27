    // Внутри Main: используем существующие обработчики, не меняя их видимость.
    private boolean pulseOn;
    private Pulse pulse;
    // Сессия поездки живёт в Activity, а не в пересоздаваемой теме.
    private long pulseLastAt, pulseTripMs;
    private float pulseLastKmh, pulseTripKm;
    private final String[] pulseStyles = {"Графит","Техно","Сканди","Сияние","Спорт"};
    private final String[] pulseGauges = {"Двойная","Авиационная","Сегментная","Градиентная","Стрелочная","Классическая"};
    private final String[] pulseNames = {"АКБ","ОЖ","Расход","В час","Средний","Обороты","Скорость","Топливо","Масло","Впуск","Снаружи","Нагрузка"};
    private final String[] pulseDefaults = {"load","intake","fuel"};
    private static final String CUSTOM_REPO = "https://github.com/SlamTGK/StradaOS-Custom";

    private void addCustomAbout(LinearLayout body) {
        LinearLayout custom = section(body, "StradaOS Custom Preview");
        row(custom, "Версия Custom", "Локальная сборка с темой Strada Pulse", Updates.currentVersion(this), null);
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
        int i = java.util.Arrays.asList(ObdBar.KEYS).indexOf(id);
        return i < 0 ? id : pulseNames[i];
    }
    private void pulseSave(SharedPreferences.Editor e) {
        e.apply();
        rebuild();
    }
    private void pulseSettings() {
        String[] actions = {prefs.getBoolean("pulse_enabled",true) ? "Вернуть штатную тему" : "Включить Strada Pulse",
            "Оформление", "Шкала скорости", "Цвет по скорости: " + (prefs.getBoolean("pulse_color",true)?"вкл":"выкл"),
            "Панель OBD", "Карточка слева: " + (prefs.getBoolean("pulse_extra",true)?"вкл":"выкл"),
            "Датчик 1","Датчик 2","Датчик 3","Настройки StradaOS",
            "Поправка скорости OBD: "+prefs.getInt("pulse_obd_offset",0)+" км/ч"};
        new android.app.AlertDialog.Builder(this).setTitle("Strada Pulse").setItems(actions,(d,i)->{
            SharedPreferences.Editor e=prefs.edit();
            if(i==0 || i==3 || i==5) {
                String key=i==0?"pulse_enabled":i==3?"pulse_color":"pulse_extra";
                pulseSave(e.putBoolean(key,!prefs.getBoolean(key,true)));
            } else if(i==4) openObdBarSettings();
            else if(i==9) openSettings();
            else if(i==10){
                String[] offsets=new String[31];
                for(int n=-15;n<=15;n++)offsets[n+15]=n==0?"Без поправки":(n>0?"+":"")+n+" км/ч";
                new android.app.AlertDialog.Builder(this).setTitle("Поправка OBD · только спидометр Pulse")
                    .setSingleChoiceItems(offsets,15+prefs.getInt("pulse_obd_offset",0),(dialog,n)->{
                        dialog.dismiss();
                        pulseSave(e.putInt("pulse_obd_offset",n-15));
                    }).setNegativeButton("Отмена",null).show();
            }
            else if(i==2){
                new android.app.AlertDialog.Builder(this).setTitle(actions[i])
                    .setSingleChoiceItems(pulseGauges,prefs.getInt("pulse_scale",5),(dialog,n)->{
                        dialog.dismiss();pulseSave(e.putInt("pulse_scale",n));
                    }).show();
            } else {
                String[] labels=i==1?pulseStyles:pulseNames;
                new android.app.AlertDialog.Builder(this).setTitle(actions[i]).setItems(labels,(dialog,n)->{
                    if(i==1) e.putInt("pulse_style",n);
                    else e.putString("pulse_sensor"+(i-6),ObdBar.KEYS[n]);
                    pulseSave(e);
                }).show();
            }
        }).show();
    }

    private final class Pulse implements Runnable {
        final int style=prefs.getInt("pulse_style",0), mode=prefs.getInt("pulse_scale",5);
        final int base=LIGHT?0xfffafafa:new int[]{0xff181c23,0xff071a25,0xff1c2939,0xff202947,0xff17181c}[style];
        final int accent=LIGHT?0xff356281:new int[]{0xffffb96a,0xff71ccdd,0xffffb366,0xff78d7b5,0xfff6876c}[style];
        final float radius=new int[]{22,10,18,24,13}[style];
        final float w=mapW, height=boardH, bottom=height-98;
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
        int tone=0, previous=1, tick;
        boolean expanded;
        List<String> keys;
        String savedKeys;
        String[] detail;

        FrameLayout box(float x,float y,float width,float ht) {
            FrameLayout f=new FrameLayout(Main.this);
            GradientDrawable bg=round(base,radius);
            panels.add(bg); f.setBackground(bg); f.setClickable(true);
            place(layer,f,x,y,width,ht);
            return f;
        }
        TextView label(FrameLayout f,String txt,float x,float y,float width,float ht,float size,boolean bold) {
            TextView t=tv(txt,size/FONT,bold?TEXT:MUTED,bold);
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
            buildAaCard();
            if(liveMap!=null) liveMap.setAttributionCentered(w*s/2,(bottom-4)*s);
            place(board,layer,0,0,w,height);
            header();
            controls();
            player();
            dashboard();
            layer.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener(){
                public void onViewAttachedToWindow(View v){ h.post(Pulse.this); }
                public void onViewDetachedFromWindow(View v){ h.removeCallbacks(Pulse.this); h.removeCallbacks(volumeStep); }
            });
            if(layer.getWindowToken()!=null) h.post(this);
            refresh();
        }
        void header(){
            float width=w-32;
            FrameLayout f=box(16,14,width,56);
            timeTv=label(f,"",5,0,97,56,32,true);
            weekday=label(f,"",106,7,78,24,14,true);
            calendarDate=label(f,"",106,29,78,20,12,false);
            weekday.setGravity(Gravity.CENTER_VERTICAL);
            calendarDate.setGravity(Gravity.CENTER_VERTICAL);
            dateTv=tv("",12,TEXT,false); greetTv=tv("",12,TEXT,false);
            search=label(f,"",184,9,124,38,13,true);
            search.setBackground(round(LIGHT?0x10000000:0x16ffffff,15));
            search.setOnClickListener(v->{
                if(internalNavigation())openNavSearch();
                else openNavApp();
            });
            search.setOnLongClickListener(v->{
                pickFor("nav_app","Navegación",this::refreshNavigationButton);
                return true;
            });
            float cell=(width-490)/4, left=316;
            for(int i=0;i<4;i++){
                float slot=cell+(i==1?28:i==0||i==2?-14:0);
                FrameLayout reading=new FrameLayout(Main.this);
                place(f,reading,left,1,slot,54);
                left+=slot;
                readingIcons[i]=image(reading,"speed",6,5,14,TEXT);
                TextView name=readingNames[i]=label(reading,"",24,3,slot-28,18,13,false);
                name.setGravity(Gravity.CENTER_VERTICAL);
                readings[i]=label(reading,"",3,21,slot-8,31,READING_SIZE,true);
                reading.setOnClickListener(v->openVehiclePanel());
            }
            for(float x:new float[]{312,width-171}){
                View line=new View(Main.this); line.setBackgroundColor(0x508091a5);
                place(f,line,x,15,Math.max(1,1/s),26);
            }
            wxIcon=image(f,"cloud",width-160,18,20,TEXT);
            wx=label(f,"—°",width-139,0,56,56,15,true);
            wx.setOnClickListener(v->showWeatherDetail());wxIcon.setOnClickListener(v->showWeatherDetail());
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
            put(search,internalNavigation()?"Поиск адреса":"Навигатор");
        }
        void controls(){
            FrameLayout nav=box(16,84,262,72);
            navHud=nav; mapTagBox=new View(Main.this);
            navTurnIc=new Nav.ManeuverView(Main.this);
            place(nav,navTurnIc,10,14,44,44);
            navDistTv=label(nav,"",61,4,190,34,22,true);
            navStepTv=label(nav,"",61,37,190,29,14,false);
            navDistTv.setGravity(Gravity.CENTER_VERTICAL);navStepTv.setGravity(Gravity.CENTER_VERTICAL);
            nav.setOnClickListener(v->openNavMenu());
            updateNavHud();
            float step=Math.min(53,(bottom-202)/6), dh=step*6+12;
            FrameLayout dock=box(16,bottom-16-dh,58,dh);
            int[] colors={0xff14815c,0xffae671c,0xff3169ba,0xffaf4564};
            for(int i=0;i<6;i++){
                float size=step-4;
                View v=i<4?cardsDockItem(i,21,false):icon(i==4?"apps":"settings",21);
                if(i<4) v.setBackground(round(colors[i],size/2));
                else{
                    int p=(int)((size-21)*s/2);v.setPadding(p,p,p,p);
                    v.setOnClickListener(i==4?b->openDrawer():b->pulseSettings());
                    if(i==5)v.setOnLongClickListener(b->{openSettings();return true;});
                }
                place(dock,v,(58-size)/2,8+step*i,size,size);
            }
            sensorBox=box(86,bottom-82,151,66);
            for(int i=0;i<3;i++){
                extra[i]=prefs.getString("pulse_sensor"+i,pulseDefaults[i]);
                side[i]=label(sensorBox,"",6,4+58*i,139,56,15,true);
                side[i].setSingleLine(false);side[i].setMaxLines(2);
            }
            sensorBox.setVisibility(prefs.getBoolean("pulse_extra",true)?View.VISIBLE:View.GONE);
            sensorBox.setOnClickListener(v->{
                expanded=!expanded;
                FrameLayout.LayoutParams p=(FrameLayout.LayoutParams)v.getLayoutParams();
                p.height=(int)((expanded?182:66)*s);p.topMargin=(int)((bottom-16)*s)-p.height;
                v.setLayoutParams(p);
            });
            sensorBox.setOnLongClickListener(v->{pulseSettings();return true;});
            FrameLayout f=box(w-86,84,70,bottom-100);
            meter=new Meter(false);
            place(layer,meter,w-(mode==4?176:86),84,mode==4?160:70,bottom-100);
            f.setOnClickListener(v->showCluster());
            if(liveMap!=null){
                // Между подсказкой манёвра (до y=156) и раскрытой карточкой (от bottom−198).
                float rowH=Math.min(52,(bottom-198-168-10)/3);
                FrameLayout zoom=box(86,168,58,3*rowH);
                for(int i=0;i<3;i++){
                    final int n=i;
                    View v;
                    if(i==2){
                        FrameLayout center=new FrameLayout(Main.this);
                        place(zoom,center,0,i*rowH,58,rowH);
                        image(center,"my_location",17,(rowH-24)/2,24,TEXT);
                        v=center;
                    } else v=label(zoom,i==0?"+":"−",0,i*rowH,58,rowH,27,true);
                    v.setContentDescription(i==0?"Приблизить карту":i==1?"Отдалить карту":"Вернуться к автомобилю");
                    v.setOnClickListener(b->{if(liveMap!=null){if(n==2){liveMap.follow();liveMap.autoZoom();}else liveMap.zoomBy(n==0?1:-1);}});
                }
            }
        }
        void player(){
            float width=w-32, x=width-788;
            FrameLayout f=box(16,bottom,width,84);
            FrameLayout song=new FrameLayout(Main.this);
            place(f,song,0,0,x,84);
            playerArt=new PlayerArt(Main.this,s,asset("ic/music_note.png"));
            playerArt.setTile(0x288090a2);
            place(song,playerArt,14,12,60,60);
            trackTv=label(song,"",86,8,x-92,28,17,true);
            artistTv=label(song,"",86,35,x-92,23,13,false);
            trackTv.setGravity(Gravity.CENTER_VERTICAL);artistTv.setGravity(Gravity.CENTER_VERTICAL);
            sourceTv=tv("",12,TEXT,false);timePosTv=tv("",12,TEXT,false);
            faroBar=new Faro.Timeline(Main.this,s,Faro.track(LIGHT),accent);
            place(song,faroBar,82,56,x-86,15);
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
                place(f,b,x+(i==0?0:i==1?48:132),17,i==1?84:48,50);
                int p=(int)((i==1?9:12)*s); b.setPadding(p,p,p,p);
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
            mute.setOnClickListener(v->setVolume(volume.getProgress()>0?0:previous));
            View divider=new View(Main.this);divider.setBackgroundColor(0x708091a5);
            place(f,divider,x+386,19,Math.max(1,1/s),46);
            speed=label(f,"—",x+394,0,116,64,50,true);
            speed.setOnClickListener(v->showCluster());
            origin=label(f,"",x+394,59,116,21,13,false);
            miniRev=label(f,"—",x+510,12,116,34,17,true);
            dial=new Meter(true);
            place(f,dial,x+510,48,116,20);
            trip1=label(f,"",x+630,10,152,30,14,true);
            trip2=label(f,"",x+630,43,152,30,14,false);
        }
        boolean dragging;
        int volumeTarget=-1, lastStep=-1, stepsLeft;
        // Как у штатных кнопок: один шаг, затем проверка ответа магнитолы.
        final Runnable volumeStep=new Runnable(){
            public void run(){
                if(pulse!=Pulse.this || !resumed || !layer.isShown()){volumeTarget=lastStep=-1;return;}
                int current=audio.getStreamVolume(AudioManager.STREAM_MUSIC);
                boolean stalled=(current==lastStep || stepsLeft--<=0) && current!=volumeTarget;
                if(!stalled && current!=volumeTarget && volumeTarget>=0){
                    try {
                        lastStep=current;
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
            if(idle)volumeStep.run();
        }
        void syncVolume(){
            int v=audio.getStreamVolume(AudioManager.STREAM_MUSIC);
            if(v>0 && volumeTarget<0)previous=v;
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
            panels.get(panels.size()-1).setCornerRadius(0);
            cluster.setVisibility(View.GONE);
            label(cluster,"STRADA PULSE",18,14,180,46,18,true);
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
        void showCluster(){cluster.setVisibility(View.VISIBLE);refresh();}
        boolean hideCluster(){
            if(cluster==null||cluster.getVisibility()!=View.VISIBLE)return false;
            cluster.setVisibility(View.GONE);return true;
        }
        void put(TextView t,String value){if(!TextUtils.equals(t.getText(),value))t.setText(value);}
        String value(String id){
            String v=ObdBar.value(id),u=ObdBar.unitOf(id);
            if("cons".equals(id)&&keys.contains("hour")&&u.equals(Obd.FUEL_H.dunit()))return "—";
            if("—".equals(v))return v;
            return v+" "+u.replace("L/100km","л/100 км").replace("L/h","л/ч").replace("rpm","об/мин");
        }
        void bindKeys(){
            String saved=prefs.getString("obd_bar_items","");
            if(saved.equals(savedKeys))return;
            savedKeys=saved;keys=ObdBar.chosen(prefs);
            for(int i=0;i<4;i++){
                TextView text=readings[i];
                View cell=(View)text.getParent();
                if(i>=keys.size()){
                    cell.setVisibility(View.GONE);
                    continue;
                }
                String key=keys.get(i);
                TextView name=readingNames[i];
                put(name,pulseLabel(key));
                fitLabel(name,13);
                ImageView icon=readingIcons[i];
                icon.setImageBitmap(asset("ic/"+ObdBar.icon(key)+".png"));
                icon.setColorFilter(LIGHT?0xff42637c:"coolant".equals(key)?0xff77cfc0:"volt".equals(key)?0xff8cb5e0:0xffe6ba7a);
                cell.setOnLongClickListener(v->{
                    Obd.Sensor sensor=ObdBar.sensor(key);
                    if("cons".equals(key)&&!keys.contains("hour")&&Obd.FUEL_H.dunit().equals(ObdBar.unitOf(key)))sensor=Obd.FUEL_H;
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
            boolean gps=lastOk&&SystemClock.elapsedRealtime()-lastFix<5000;
            float km=Float.isNaN(ob)?(gps?lastKmh:Float.NaN):ob;
            long now=SystemClock.elapsedRealtime(),elapsed=now-pulseLastAt;
            if(pulseLastAt>0&&elapsed<=2500&&pulseLastKmh>=2&&km>=0&&km<300){
                pulseTripKm+=(pulseLastKmh+km)*elapsed/7200000f;
                pulseTripMs+=elapsed;
            }
            pulseLastKmh=km; pulseLastAt=now;
            String src=Float.isNaN(km)?"":Float.isNaN(ob)?"GPS":"OBD";
            put(origin,src.isEmpty()?unit:unit+" · "+src);
            put(fullUnit,src.isEmpty()?unit:unit+" · "+src);
            // Сохраняем ноль и плавно вводим поправку до 20 км/ч. Данные ЭБУ не меняем.
            float shown=Float.isNaN(ob)?km:km+prefs.getInt("pulse_obd_offset",0)*Math.min(1f,km/20f);
            float conv=useMph()?shown*.621371f:shown;
            int v=Float.isNaN(km)?-1:km<2?0:Math.max(0,Math.round(Float.isNaN(ob)?speedFix(conv):conv));
            String digits=v<0?"—":Integer.toString(v);
            boolean tinted=v>0&&prefs.getBoolean("pulse_color",true);
            int color=!tinted?accent:
                km<40?(LIGHT?0xff775000:0xffffd264):km<=60?(LIGHT?0xff146244:0xff63e5a6):
                km<70?(LIGHT?0xff873e16:0xffffab63):(LIGHT?0xff912e39:0xffff828c);
            if(color!=tone){
                tone=color;
                int surface=!tinted?base:Color.rgb((Color.red(base)*82+Color.red(tone)*18)/100,
                    (Color.green(base)*82+Color.green(tone)*18)/100,(Color.blue(base)*82+Color.blue(tone)*18)/100);
                for(GradientDrawable bg:panels)bg.setColor(surface);
                speed.setTextColor(tinted?tone:TEXT);
                largeSpeed.setTextColor(tinted?tone:TEXT);
                if(SDK>=21){volume.setProgressTintList(android.content.res.ColorStateList.valueOf(tone));volume.setThumbTintList(android.content.res.ColorStateList.valueOf(tone));}
            }
            boolean hasRpm=!"—".equals(ObdBar.value("rpm"));
            int rpm=hasRpm?Math.round(Obd.RPM.value):-1;
            String rpmText=(rpm<0?"—":String.valueOf(rpm))+" об/мин";
            put(miniRev,rpmText);
            meter.set(v,rpm);
            dial.set(v,rpm);
            put(speed,digits);
            boolean readingsVisible=prefs.getBoolean("obd_bar",true);
            for(int i=0;i<keys.size();i++){
                String k=keys.get(i), val=value(k);
                TextView reading=readings[i];
                View cell=(View)reading.getParent();
                cell.setVisibility(readingsVisible?View.VISIBLE:View.INVISIBLE);
                if(!TextUtils.equals(reading.getText(),val)){
                    reading.setText(val);
                    fitLabel(reading,READING_SIZE);
                }
                cell.setContentDescription(pulseLabel(k)+" "+val);
            }
            for(int i=0;i<3;i++)put(side[i],pulseLabel(extra[i])+(i==0?(expanded?"  ▾":"  ▴"):"")+"\n"+value(extra[i]));
            if(cluster.getVisibility()==View.VISIBLE){
                fullDial.set(v,rpm);
                put(largeSpeed,digits);put(rev,rpmText);
                for(int i=0;i<6;i++)put(big[i],pulseLabel(detail[i])+"\n"+value(detail[i]));
            }
            if(tick++%4==0){
                if(!TextUtils.equals(timeTv.getText(),lastTime)){
                    lastTime=timeTv.getText().toString();
                    fitLabel(timeTv,32);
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
                syncVolume();
                Weather.Now n=prefs.getBoolean("weather_on",true)?weatherNow:null;
                put(wx,n==null?"—°":Math.round(n.temp)+"°");
                wxIcon.setImageBitmap(asset("ic/"+(n==null?"cloud":Weather.icon(n.code,n.day))+".png"));
                String a,b;
                if(Nav.active!=null){
                    a="До цели   "+Nav.fmtStepDist(Nav.remDistM,useMph());
                    b="Прибытие   "+I18n.sdf("HH:mm").format(new Date(System.currentTimeMillis()+(long)(Nav.remDurS*1000)));
                }else{
                    a="За поездку   "+String.format(java.util.Locale.getDefault(),"%.1f %s",useMph()?pulseTripKm*.621371:pulseTripKm,useMph()?"mi":"км");
                    b="В пути   "+String.format(java.util.Locale.ROOT,"%02d:%02d",pulseTripMs/3600000,pulseTripMs/60000%60);
                }
                put(trip1,a);put(trip2,b);put(bigTrip,a+"       ·       "+b);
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
            final boolean small, full;
            final android.graphics.Paint p=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
            int velocity=-2,rpm=-2,ink,limit;
            Meter(boolean mini){this(mini,false);}
            Meter(boolean mini,boolean large){super(Main.this);small=mini;full=large;p.setTextAlign(android.graphics.Paint.Align.CENTER);}
            void set(int v,int r){
                int next=small||full?0:limitShown();
                if(v==velocity&&ink==tone&&next==limit&&(r==rpm||full||(!small&&mode!=0)))return;
                velocity=v;rpm=r;ink=tone;limit=next;invalidate();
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
                if(full){
                    p.setStyle(android.graphics.Paint.Style.STROKE);p.setStrokeWidth(7);
                    float d=H-28;
                    android.graphics.RectF oval=new android.graphics.RectF(14,14,14+d,14+d);
                    p.setColor(0x508090a3);c.drawArc(oval,135,270,false,p);
                    float max=useMph()?140:220;
                    if(velocity>0){p.setColor(ink);c.drawArc(oval,135,270*Math.min(1,velocity/max),false,p);}
                    p.setStyle(android.graphics.Paint.Style.FILL);
                    return;
                }
                if(small){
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
                    number(c,"SPEED",21,16,9,MUTED,false);
                    number(c,"RPM",54,16,9,MUTED,false);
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
                        p.setShader(gradient);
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
                    number(c,""+i,dual?13:47,y,dual?11:tape?16:13,MUTED,false);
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
                    number(c,""+limit,lx,ly,header?12:dual?11:14,gold,true);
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
