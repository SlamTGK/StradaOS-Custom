    private final String[] pulseLayouts={"Обычный","Ночной янтарь","Маршрут","Крупные цифры"};
    private final String[] pulseTopDefaults={"coolant","cons","volt","hour"};
    private String pulseSensor(int i){
        try{
            String value=prefs.getString("pulse_sensor"+i,pulseDefaults[i]);
            if(java.util.Arrays.asList(pulseIds).contains(value))return value;
        }catch(ClassCastException ignored){}
        return pulseDefaults[i];
    }
    private final class PulseSettings {
        final android.app.Dialog dialog=new android.app.Dialog(Main.this,android.R.style.Theme_Black_NoTitleBar_Fullscreen);
        final LinearLayout rootBox=column(), sidebar=column(), body=column();
        final android.widget.ScrollView scroll=new android.widget.ScrollView(Main.this);
        final String[] tabs={"Оформление","Приборы","Датчики","Карта и звук","Автомобиль"};
        final String[] gain={"Мягкая","Обычная","Яркая"};
        final int paper=LIGHT?0xffeef3f6:0xff101720, card=LIGHT?0xffffffff:0xff202c39;
        final int active=LIGHT?0xff12685a:0xff78e3c2, selected=LIGHT?Color.WHITE:0xff10241e;
        final float k=Math.min(root.getWidth()/1024f,root.getHeight()/600f);
        int tab,style=pulseInt("pulse_style",0,0,4),scale=pulseInt("pulse_scale",5,0,5);
        int shift=pulseInt("pulse_obd_offset",0,-15,15),strength=pulseInt("pulse_strength",1,0,2);
        int layout=pulseInt("pulse_layout",0,0,3);
        boolean orbit=pulseBool("orbit",false), instrumentsRight=pulseBool("orbit_right",false);
        boolean tint=pulseBool("pulse_color",true), extra=pulseBool("pulse_extra",true);
        boolean bar=prefs.getBoolean("obd_bar",true), right=pulseBool("pulse_right",false);
        boolean gps=pulseBool("pulse_status",true), large=pulseBool("pulse_media",false);
        boolean mono=pulseBool("pulse_mono",false), dirty;
        final List<String> top=new ArrayList<>(ObdBar.chosen(prefs));
        final String[] side={pulseSensor(0),pulseSensor(1),pulseSensor(2)};
        final Runnable live=new Runnable(){public void run(){
            if(!dialog.isShowing()||tab!=4)return;
            if(summary!=null)summary.setText(pulseSummary());
            h.postDelayed(this,1000);
        }};
        TextView summary;
        int px(float n){return Math.round(n*k);}
        LinearLayout column(){LinearLayout c=new LinearLayout(Main.this);c.setOrientation(LinearLayout.VERTICAL);return c;}
        LinearLayout rowOf(LinearLayout parent,int height){
            LinearLayout r=new LinearLayout(Main.this);
            parent.addView(r,new LinearLayout.LayoutParams(-1,px(height)));
            return r;
        }
        TextView item(LinearLayout parent,String name,boolean on,Runnable action){
            TextView t=new TextView(Main.this);
            t.setText(name);t.setTextColor(on?selected:TEXT);t.setGravity(Gravity.CENTER);
            t.setTextSize(TypedValue.COMPLEX_UNIT_PX,px(22));
            t.setBackground(round(on?active:card,16));
            boolean vertical=parent.getOrientation()==LinearLayout.VERTICAL;
            LinearLayout.LayoutParams p=vertical?new LinearLayout.LayoutParams(-1,px(parent==sidebar?61:68)):new LinearLayout.LayoutParams(0,-1,1);
            p.setMargins(px(5),px(4),px(5),px(4));parent.addView(t,p);
            if(action!=null)t.setOnClickListener(v->action.run());
            return t;
        }
        void show(){
            dialog.setContentView(rootBox);
            dialog.setCanceledOnTouchOutside(false);
            dialog.setOnDismissListener(d->h.removeCallbacks(live));
            dialog.setOnKeyListener((d,key,event)->{
                if(key!=KeyEvent.KEYCODE_BACK)return false;
                if(event.getAction()==KeyEvent.ACTION_UP)leave(null);
                return true;
            });
            rootBox.setBackgroundColor(paper);
            rootBox.setPadding(px(14),px(10),px(14),px(10));
            LinearLayout middle=new LinearLayout(Main.this);
            rootBox.addView(middle,new LinearLayout.LayoutParams(-1,0,1));
            middle.addView(sidebar,new LinearLayout.LayoutParams(px(254),-1));
            scroll.addView(body);
            middle.addView(scroll,new LinearLayout.LayoutParams(0,-1,1));
            LinearLayout footer=rowOf(rootBox,76);
            item(footer,"Отменить",false,dialog::dismiss);
            item(footer,"Сброс раздела",false,()->confirm("Сбросить раздел «"+tabs[tab]+"»?",this::reset));
            item(footer,"Применить",true,this::apply);
            dialog.show();render();
        }
        void confirm(String question,Runnable yes){
            new android.app.AlertDialog.Builder(Main.this).setTitle(question)
                .setPositiveButton("Да",(d,i)->yes.run()).setNegativeButton("Отмена",null).show();
        }
        void leave(Runnable after){
            Runnable close=()->{dialog.dismiss();if(after!=null)after.run();};
            if(!dirty){close.run();return;}
            new android.app.AlertDialog.Builder(Main.this).setTitle("Сохранить изменения?")
                .setPositiveButton("Применить",(d,i)->{apply();if(after!=null)after.run();})
                .setNegativeButton("Не сохранять",(d,i)->close.run()).setNeutralButton("Назад",null).show();
        }
        void apply(){
            if(!dirty){dialog.dismiss();return;}
            boolean rebuildNeeded=pulse==null||style!=pulse.style||scale!=pulse.mode||layout!=pulse.layout
                ||orbit!=pulse.orbit||instrumentsRight!=pulse.instrumentsRight
                ||right!=pulseBool("pulse_right",false)||large!=pulseBool("pulse_media",false)
                ||!top.equals(ObdBar.chosen(prefs));
            SharedPreferences.Editor e=prefs.edit().putInt("pulse_style",style).putInt("pulse_scale",scale)
                .putBoolean("orbit",orbit).putBoolean("orbit_right",instrumentsRight)
                .putInt("pulse_layout",layout).putInt("pulse_obd_offset",shift).putInt("pulse_strength",strength)
                .putBoolean("pulse_color",tint).putBoolean("pulse_extra",extra).putBoolean("pulse_mono",mono)
                .putBoolean("pulse_right",right).putBoolean("pulse_status",gps).putBoolean("pulse_media",large)
                .putBoolean("obd_bar",bar).putString("obd_bar_items",TextUtils.join(",",top));
            for(int i=0;i<3;i++)e.putString("pulse_sensor"+i,side[i]);
            if(pulse==null||orbit!=pulse.orbit||instrumentsRight!=pulse.instrumentsRight)orbitWide=false;
            e.apply();dialog.dismiss();
            if(rebuildNeeded)rebuild();
            else {
                System.arraycopy(side,0,pulse.extra,0,3);
                pulse.sensorBox.setVisibility(extra&&!orbit?View.VISIBLE:View.GONE);
                pulse.savedKeys=null;pulse.tone=0;pulse.tick=0;pulse.refresh();
            }
        }
        void reset(){
            if(tab==0){style=layout=0;tint=true;strength=1;orbit=instrumentsRight=false;}
            if(tab==1){scale=5;shift=0;mono=false;}
            if(tab==2){
                top.clear();java.util.Collections.addAll(top,pulseTopDefaults);bar=extra=true;
                System.arraycopy(pulseDefaults,0,side,0,3);
            }
            if(tab==3){right=large=false;gps=true;}
            if(tab==4){toast("Здесь только показания");return;}
            update();
        }
        void update(){dirty=true;render();}
        void render(){
            h.removeCallbacks(live);
            sidebar.removeAllViews();body.removeAllViews();
            item(sidebar,orbit?"STRADA  ORBIT":"STRADA  PULSE",false,null).setTextColor(active);
            for(int i=0;i<tabs.length;i++){
                final int n=i;
                item(sidebar,tabs[i],tab==i,()->{tab=n;scroll.scrollTo(0,0);render();});
            }
            item(sidebar,"Настройки StradaOS",false,()->leave(Main.this::openSettings)).setTextSize(TypedValue.COMPLEX_UNIT_PX,px(19));
            if(tab==0)appearance();
            if(tab==1)instruments();
            if(tab==2)sensors();
            if(tab==3){
                item(body,"Кнопки карты   ·   "+(right?"справа":"слева"),false,()->{right=!right;update();});
                item(body,"Состояние карты и GPS   ·   "+state(gps),gps,()->{gps=!gps;update();});
                item(body,"Крупные медиакнопки   ·   "+state(large),large,()->{large=!large;update();});
                item(body,"Выбрать навигатор   ›",false,()->leave(()->pickFor("nav_app","Navegación",()->{if(pulse!=null)pulse.refreshNavigationButton();})));
                item(body,"Диагностика плеера   ›",false,()->leave(Main.this::showPlayerDiag));
            }
            if(tab==4){
                summary=item(rowOf(body,340),"",false,null);
                summary.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
                summary.setPadding(px(24),0,px(8),0);
                item(body,"Сканер OBD-II   ›",false,()->leave(()->{settingsSub="obd";showSettings(C_VEHICLE);}));
                item(body,"Копии перед сбросом   ›",false,Main.this::pulseCopies);
                live.run();
            }
        }
        String state(boolean yes){return yes?"вкл":"выкл";}
        void appearance(){
            LinearLayout themes=rowOf(body,68);
            item(themes,"Strada Pulse",!orbit,()->{orbit=false;update();});
            item(themes,"Strada Orbit",orbit,()->{orbit=true;update();});
            if(orbit){
                LinearLayout sides=rowOf(body,74);
                item(sides,"Приборы слева",!instrumentsRight,()->{instrumentsRight=false;update();});
                item(sides,"Приборы справа",instrumentsRight,()->{instrumentsRight=true;update();});
                item(body,"Кнопка в нижнем углу карты скрывает приборы",false,null);
                item(body,"Под шкалой — первые три датчика верхней панели",false,null);
                return;
            }
            LinearLayout colors=rowOf(body,78);
            for(int i=0;i<5;i++){
                final int n=i;
                TextView t=item(colors,(style==i?"✓ ":"")+pulseStyles[i],false,()->{style=n;update();});
                t.setBackground(round(pulseBase(n),16));t.setTextColor(pulseAccent(n));
                t.setTextSize(TypedValue.COMPLEX_UNIT_PX,px(20));
            }
            LinearLayout layouts=rowOf(body,84);
            for(int i=0;i<4;i++){
                final int n=i;
                item(layouts,pulseLayouts[n],layout==n,()->{layout=n;update();}).setTextSize(TypedValue.COMPLEX_UNIT_PX,px(20));
            }
            LinearLayout levels=rowOf(body,70);
            item(levels,"Цвет   "+state(tint),tint,()->{tint=!tint;update();});
            for(int i=0;i<3;i++){
                final int n=i;
                item(levels,gain[i],tint&&strength==i,()->{strength=n;tint=true;update();});
            }
            LinearLayout samples=rowOf(body,76);
            for(int v:new int[]{25,52,65,75}){
                int ink=tint?pulseInk(v):pulseAccent(style);
                TextView t=item(samples,v+" км/ч",false,null);
                t.setTextColor(ink);t.setBackground(round(tint?pulseMix(pulseBase(style),ink,strength):pulseBase(style),14));
            }
            item(body,"День / ночь   ·   "+(LIGHT?"светлая":"тёмная")+"   ·   настройки StradaOS  ›",false,()->leave(()->showSettings(C_LOOK)));
            boolean enabled=pulseBool("pulse_enabled",true);
            String label=enabled?"Вернуть штатную тему":"Включить Strada Pulse";
            item(body,label,false,()->confirm(label+"? Несохранённые изменения будут отменены.",()->{
                dialog.dismiss();prefs.edit().putBoolean("pulse_enabled",!enabled).apply();rebuild();
            }));
        }
        void instruments(){
            String[] icons={"▏▥","↕ 52","▥","▰","▲","┝"};
            for(int j=0;j<2;j++){
                LinearLayout r=rowOf(body,92);
                for(int i=3*j;i<3*j+3;i++){
                    final int n=i;
                    item(r,icons[i]+"\n"+pulseGauges[i],scale==i,()->{scale=n;update();});
                }
            }
            LinearLayout delta=rowOf(body,78);
            item(delta,"−",false,()->{shift=Math.max(-15,shift-1);update();});
            item(delta,"OBD  "+(shift>0?"+":"")+shift+" км/ч",false,null);
            item(delta,"+",false,()->{shift=Math.min(15,shift+1);update();});
            item(delta,"Обнулить",false,()->{shift=0;update();});
            item(body,"Пример: ЭБУ 52 → экран "+(52+shift)+" км/ч   ·   GPS без изменений",false,null);
            if(scale==3)item(body,"Однотонная заливка   ·   "+state(mono),mono,()->{mono=!mono;update();});
            item(body,"Сверить скорость OBD и GPS   ›",false,()->{tab=4;render();});
        }
        void sensors(){
            item(body,"Верхняя панель OBD   ·   "+state(bar),bar,()->{bar=!bar;update();});
            LinearLayout r=rowOf(body,90);
            for(int i=0;i<4;i++){
                final int n=i;
                item(r,i<top.size()?(i+1)+"  "+pulseLabel(top.get(i)):"＋",false,()->pick(true,Math.min(n,top.size())));
            }
            item(body,"Карточка слева   ·   "+state(extra),extra,()->{extra=!extra;update();});
            r=rowOf(body,90);
            for(int i=0;i<3;i++){
                final int n=i;
                item(r,(i+1)+"  "+pulseLabel(side[i]),false,()->pick(false,n));
            }
            item(body,"Выбор занятого датчика меняет позиции местами",false,null);
            item(body,"Штатная панель OBD   ›",false,()->leave(Main.this::openObdBarSettings));
        }
        void pick(boolean header,int index){
            List<String> fields=header?top:java.util.Arrays.asList(side);
            List<String> choices=new ArrayList<>(java.util.Arrays.asList(pulseNames));
            if(header&&index<fields.size())choices.add("Убрать");
            new android.app.AlertDialog.Builder(Main.this).setTitle("Датчик "+(index+1))
                .setItems(choices.toArray(new String[0]),(d,n)->{
                    if(n==pulseIds.length)fields.remove(index);
                    else{
                        String key=pulseIds[n];int old=fields.indexOf(key);
                        if(index==fields.size()){
                            if(old>=0){toast("Датчик уже выбран");return;}
                            fields.add(key);
                        }else{
                            if(old>=0)fields.set(old,fields.get(index));
                            fields.set(index,key);
                        }
                    }
                    update();
                }).show();
        }
    }
