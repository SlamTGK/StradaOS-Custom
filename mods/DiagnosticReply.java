package com.stradaos.launcher;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Строгий разбор только для копии перед сбросом. Неизвестный формат отменяет сброс. */
final class DiagnosticReply {
    static List<String> parse(String raw, boolean can, boolean pending) {
        String[] lines = raw.trim().split("[\r\n]+");
        if (can && lines[0].matches("[0-9A-F]{3}")) {
            int length = Integer.parseInt(lines[0], 16);
            StringBuilder joined = new StringBuilder();
            for (int n = 1; n < lines.length; n++) {
                String prefix = Integer.toHexString((n-1)%16).toUpperCase(Locale.US) + ":";
                if (!lines[n].startsWith(prefix)) return null;
                String frame = lines[n].substring(prefix.length());
                if (frame.length() != 2*Math.min(n==1?6:7, length-joined.length()/2)
                        || frame.isEmpty()) return null;
                joined.append(frame);
            }
            if (joined.length()!=length*2) return null;
            lines = new String[]{joined.toString()};
        }
        List<String> out = new ArrayList<>();
        for (String line : lines) {
            if (!line.startsWith(pending?"47":"43") || !line.matches("[0-9A-F]+") || line.length()<4) return null;
            int start = can?4:2;
            if ((line.length()-start)%4!=0) return null;
            if (can && Integer.parseInt(line.substring(2,4),16)!=(line.length()-4)/4) return null;
            boolean padding=false;
            for (int i=start; i<line.length(); i+=4) {
                int v = Integer.parseInt(line.substring(i,i+4),16);
                if (!can && v==0) { padding=true; continue; }
                if (padding || v==0) return null;
                String code = "PCBU".charAt(v>>14)+String.format(Locale.US,"%04X",v&0x3fff);
                if (!out.contains(code)) out.add(code);
            }
        }
        return out;
    }
}
