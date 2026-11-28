/*
 * T05_Estaticos.java
 * Metodos static com parametros mistos, recursao (fatorial, fibonacci,
 * torre de Hanoi contando movimentos), campos static nao-final, bloco
 * static de inicializacao (ordem de <clinit>) e static final em expressoes.
 */
public class T05_Estaticos {

    // Campo static nao-final: estado mutavel compartilhado.
    static int contador = 0;

    // Constante static final usada em expressoes.
    static final int BASE = 100;

    // Bloco static: executa na inicializacao da classe (<clinit>).
    static {
        System.out.println("bloco static executou");
        contador = BASE;
    }

    // Metodo static com parametros mistos.
    static String mistura(int i, long l, double d, String s) {
        return s + "|" + i + "|" + l + "|" + d;
    }

    // Fatorial recursivo.
    static long fatorial(int n) {
        if (n <= 1) {
            return 1L;
        }
        return n * fatorial(n - 1);
    }

    // Fibonacci recursivo.
    static int fibonacci(int n) {
        if (n < 2) {
            return n;
        }
        return fibonacci(n - 1) + fibonacci(n - 2);
    }

    // Hanoi: retorna o numero de movimentos.
    static int hanoi(int n, char origem, char destino, char auxiliar) {
        if (n == 0) {
            return 0;
        }
        int mov = hanoi(n - 1, origem, auxiliar, destino);
        mov += 1;
        mov += hanoi(n - 1, auxiliar, destino, origem);
        return mov;
    }

    // Metodo static que altera o campo static.
    static void incrementa(int quanto) {
        contador += quanto;
    }

    public static void main(String[] args) {
        System.out.println("contador inicial (apos clinit): " + contador);

        System.out.println("mistura: " + mistura(42, 10000000000L, 2.5, "abc"));

        System.out.println("fatorial(0): " + fatorial(0));
        System.out.println("fatorial(5): " + fatorial(5));
        System.out.println("fatorial(10): " + fatorial(10));

        System.out.println("fibonacci(0): " + fibonacci(0));
        System.out.println("fibonacci(10): " + fibonacci(10));
        System.out.println("fibonacci(15): " + fibonacci(15));

        System.out.println("hanoi(1): " + hanoi(1, 'A', 'C', 'B'));
        System.out.println("hanoi(3): " + hanoi(3, 'A', 'C', 'B'));
        System.out.println("hanoi(4): " + hanoi(4, 'A', 'C', 'B'));

        // Usa static final em expressao.
        int soma = BASE + 23;
        System.out.println("BASE + 23: " + soma);

        // Muta o campo static nao-final.
        incrementa(5);
        System.out.println("contador apos +5: " + contador);
        incrementa(95);
        System.out.println("contador apos +95: " + contador);
    }
}
