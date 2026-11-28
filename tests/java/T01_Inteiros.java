/*
 * T01_Inteiros.java
 * Bateria de operacoes com inteiros (int): + - * / %, overflow,
 * divisao/resto por -1 no MIN_VALUE, shifts com contagem > 31,
 * operadores bit a bit, incremento, += e casts que truncam.
 * Valores calculados em variaveis locais nao-finais para forcar a
 * execucao dos bytecodes em tempo de execucao.
 */
public class T01_Inteiros {

    public static void main(String[] args) {
        // --- Soma, subtracao, multiplicacao com negativos ---
        int a = 7, b = 3;
        System.out.println("iadd basico: " + (a + b));
        int c = 7, d = 10;
        System.out.println("isub basico: " + (c - d));
        int e = -7, f = 3;
        System.out.println("imul negativo: " + (e * f));

        // --- Divisao e resto com negativos (truncam para zero) ---
        int g = 7, h = -2;
        System.out.println("idiv 7/-2: " + (g / h));
        int i = -7, j = 2;
        System.out.println("idiv -7/2: " + (i / j));
        int k = 7, l = -2;
        System.out.println("irem 7%-2: " + (k % l));
        int m = -7, n = 2;
        System.out.println("irem -7%2: " + (m % n));

        // --- Overflow de 32 bits (wraparound) ---
        int max = Integer.MAX_VALUE;
        int ovf = max + 1;
        System.out.println("MAX_VALUE + 1: " + ovf);
        int min = Integer.MIN_VALUE;
        int ovf2 = min - 1;
        System.out.println("MIN_VALUE - 1: " + ovf2);

        // --- MIN_VALUE / -1 e MIN_VALUE % -1 ---
        int minv = Integer.MIN_VALUE;
        int divMin = minv / -1;
        System.out.println("MIN_VALUE / -1: " + divMin);
        int minv2 = Integer.MIN_VALUE;
        int remMin = minv2 % -1;
        System.out.println("MIN_VALUE % -1: " + remMin);

        // --- Shifts com contagem que excede o tamanho (mascara 31) ---
        int one = 1;
        int sh33 = 33;
        System.out.println("1 << 33: " + (one << sh33));
        int neg8 = -8;
        int sh35 = 35;
        System.out.println("-8 >> 35: " + (neg8 >> sh35));
        int neg8b = -8;
        int sh35b = 35;
        System.out.println("-8 >>> 35: " + (neg8b >>> sh35b));

        // --- Operadores bit a bit ---
        int p = 12, q = 10;
        System.out.println("12 & 10: " + (p & q));
        System.out.println("12 | 10: " + (p | q));
        System.out.println("12 ^ 10: " + (p ^ q));
        int r = 12;
        System.out.println("~12: " + (~r));

        // --- Incremento pos-fixado e composto ---
        int s = 5;
        int antes = s++;
        int depois = s;
        System.out.println("i++ antes/depois: " + antes + " " + depois);
        int t = 100;
        t += 200;
        System.out.println("i += 200: " + t);

        // --- Casts que truncam para fora da faixa ---
        int vByte = 200;
        byte byteTrunc = (byte) vByte;
        System.out.println("(byte)200: " + byteTrunc);
        int vByte2 = -129;
        byte byteTrunc2 = (byte) vByte2;
        System.out.println("(byte)-129: " + byteTrunc2);
        int vChar = 70000;
        char charTrunc = (char) vChar;
        System.out.println("(char)70000 como int: " + (int) charTrunc);
        int vShort = 40000;
        short shortTrunc = (short) vShort;
        System.out.println("(short)40000: " + shortTrunc);
    }
}
