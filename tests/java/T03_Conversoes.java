/*
 * T03_Conversoes.java
 * Conversoes numericas: i2l i2f i2d l2i l2f l2d f2i f2l f2d d2i d2l d2f
 * i2b i2c i2s, com saturacao de float/double para inteiros (NaN -> 0,
 * fora da faixa -> limites) e comparacoes envolvendo NaN.
 */
public class T03_Conversoes {

    public static void main(String[] args) {
        // --- int -> long/float/double ---
        int i1 = 100000;
        long l1 = i1;
        System.out.println("i2l 100000: " + l1);
        int i2 = 16777217; // perde precisao em float
        float f1 = i2;
        System.out.println("i2f 16777217: " + f1);
        int i3 = 123456789;
        double d1 = i3;
        System.out.println("i2d 123456789: " + d1);

        // --- long -> int/float/double ---
        long bl = 4294967296L;
        int li = (int) bl;
        System.out.println("l2i 4294967296: " + li);
        long fl = 1234567890123L;
        float lf = fl;
        System.out.println("l2f 1234567890123: " + lf);
        long dlong = 9007199254740993L;
        double ld = dlong;
        System.out.println("l2d 9007199254740993: " + ld);

        // --- float -> int/long/double com saturacao ---
        float fbig = 1e10f;
        int f2i = (int) fbig;
        System.out.println("(int)1e10f: " + f2i);
        float fnan = Float.NaN;
        int f2in = (int) fnan;
        System.out.println("(int)Float.NaN: " + f2in);
        float fneg = -1e10f;
        int f2ineg = (int) fneg;
        System.out.println("(int)-1e10f: " + f2ineg);
        float fbig2 = 1e20f;
        long f2l = (long) fbig2;
        System.out.println("(long)1e20f: " + f2l);
        float fsmall = 3.14f;
        double f2d = fsmall;
        System.out.println("(double)3.14f: " + f2d);

        // --- double -> int/long/float com saturacao ---
        double dbig = 1e20;
        int d2i = (int) dbig;
        System.out.println("(int)1e20: " + d2i);
        double dnan = Double.NaN;
        int d2in = (int) dnan;
        System.out.println("(int)Double.NaN: " + d2in);
        double dneg = -1e30;
        long d2l = (long) dneg;
        System.out.println("(long)-1e30: " + d2l);
        double dprec = 1.23456789012345;
        float d2f = (float) dprec;
        System.out.println("(float)1.23456789012345: " + d2f);
        double dbil = 1e9;
        int d2i2 = (int) dbil;
        System.out.println("(int)1e9: " + d2i2);

        // --- int -> byte/char/short (truncamento) ---
        int ib = 200;
        byte b1 = (byte) ib;
        System.out.println("i2b 200: " + b1);
        int ib2 = -129;
        byte b2 = (byte) ib2;
        System.out.println("i2b -129: " + b2);
        int ic = 70000;
        char c1 = (char) ic;
        System.out.println("i2c 70000 como int: " + (int) c1);
        int is = 40000;
        short s1 = (short) is;
        System.out.println("i2s 40000: " + s1);

        // --- Comparacoes com NaN ---
        float fn = Float.NaN;
        double dn = Double.NaN;
        System.out.println("(double)Float.NaN == Double.NaN: " + ((double) fn == dn));
        System.out.println("(float)Double.NaN == Float.NaN: " + ((float) dn == fn));
        System.out.println("(double)Float.NaN != Double.NaN: " + ((double) fn != dn));
    }
}
