package com.stradaos.launcher;
import java.util.List;
class DiagnosticReplyTest {
    static void check(boolean can, String data, String expected) {
        List<String> got=DiagnosticReply.parse(data,can,false);
        if(!String.valueOf(got).equals(expected))throw new AssertionError(data+": "+got);
    }
    public static void main(String[] args) {
        for(String bad:new String[]{"","43","4300","43071","430711\r43","430711\rNODATA","4300000711","470711"})
            check(false,bad,"null");
        check(false,"43071100000000","[P0711]");
        check(false,"430000","[]");
        check(false,"430711\r430123","[P0711, P0123]");
        check(true,"4300","[]");
        check(true,"43010711","[P0711]");
        check(true,"43020711","null");
        check(true,"43010000","null");
        check(true,"008\r0:430307110123\r1:0456","[P0711, P0123, P0456]");
        check(true,"008\r0:430307110123\r2:0456","null");
        check(true,"008\r0:430307110123","null");
        if(!DiagnosticReply.parse("470711",false,true).contains("P0711"))throw new AssertionError();
    }
}
