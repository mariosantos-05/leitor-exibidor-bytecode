/*
 * T02_LongDouble.java
 * Bateria equivalente para long (overflow, MIN/-1, shifts > 63) e
 * aritmetica de double/float (incluindo divisao por zero, -0.0,
 * NaN e o operador de resto).
 */
public class T02_LongDouble {

    public static void main(String[] args) {
        // --- Long: soma, subtracao, multiplicacao, divisao, resto ---
        long la = 7000000000L, lb = 3L;
        System.out.println("ladd long: " + (la + lb));
        long lc = 7L, ld = 10L;
        System.out.println("lsub long: " + (lc - ld));
        long le = -7L, lf = 3000000000L;
        System.out.println("lmul long: " + (le * lf));
        long lg = 7L, lh = -2L;
        System.out.println("ldiv 7/-2: " + (lg / lh));
        long li = 7L, lj = -2L;
        System.out.println("lrem 7%-2: " + (li % lj));

        // --- Overflow de 64 bits ---
        long lmax = Long.MAX_VALUE;
        long lovf = lmax + 1L;
        System.out.println("Long.MAX_VALUE + 1: " + lovf);
        long lmin = Long.MIN_VALUE;
        long lovf2 = lmin - 1L;
        System.out.println("Long.MIN_VALUE - 1: " + lovf2);

        // --- MIN_VALUE / -1 e % -1 ---
        long lminv = Long.MIN_VALUE;
        long ldivMin = lminv / -1L;
        System.out.println("Long.MIN_VALUE / -1: " + ldivMin);
        long lminv2 = Long.MIN_VALUE;
        long lremMin = lminv2 % -1L;
        System.out.println("Long.MIN_VALUE % -1: " + lremMin);

        // --- Shifts com contagem > 63 (mascara 63) ---
        long lone = 1L;
        int lsh65 = 65;
        System.out.println("1L << 65: " + (lone << lsh65));
        long lneg8 = -8L;
        int lsh67 = 67;
        System.out.println("-8L >> 67: " + (lneg8 >> lsh67));
        long lneg8b = -8L;
        int lsh67b = 67;
        System.out.println("-8L >>> 67: " + (lneg8b >>> lsh67b));

        // --- Double: aritmetica basica ---
        double da = 7.5, db = 2.0;
        System.out.println("dadd 7.5+2.0: " + (da + db));
        System.out.println("dsub 7.5-2.0: " + (da - db));
        System.out.println("dmul 7.5*2.0: " + (da * db));
        System.out.println("ddiv 7.5/2.0: " + (da / db));
        System.out.println("drem 7.5%2.0: " + (da % db));

        // --- Float: aritmetica basica ---
        float fa = 7.5f, fb = 2.0f;
        System.out.println("fadd 7.5+2.0: " + (fa + fb));
        System.out.println("fsub 7.5-2.0: " + (fa - fb));
        System.out.println("fmul 7.5*2.0: " + (fa * fb));
        System.out.println("fdiv 7.5/2.0: " + (fa / fb));
        System.out.println("frem 7.5%2.0: " + (fa % fb));

        // --- Divisao por zero em ponto flutuante (sem excecao) ---
        double zero = 0.0;
        double pos = 1.0;
        double neg = -1.0;
        System.out.println("1.0/0.0: " + (pos / zero));
        System.out.println("-1.0/0.0: " + (neg / zero));
        System.out.println("0.0/0.0: " + (zero / zero));
        System.out.println("fim fdiv: " + (1.0f / 0.0f));
        System.out.println("fim negativo: " + (-1.0f / 0.0f));
        System.out.println("fim nan: " + (0.0f / 0.0f));

        // --- -0.0 e comparacao NaN ---
        double negZero = -0.0;
        System.out.println("negativo zero: " + negZero);
        double nan = zero / zero;
        System.out.println("NaN != NaN: " + (nan != nan));
        System.out.println("NaN == NaN: " + (nan == nan));

        // --- Resto fmod ---
        double frema = 5.5, fremb = 2.0;
        System.out.println("fmod 5.5%2.0: " + (frema % fremb));

        // --- Overflow de float vira Infinity ---
        float fmax = Float.MAX_VALUE;
        float fovf = fmax * 2.0f;
        System.out.println("Float.MAX_VALUE * 2: " + fovf);
    }
}
