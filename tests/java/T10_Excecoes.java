/*
 * T10_Excecoes.java
 * Excecoes: ArithmeticException (getMessage), NullPointerException e
 * ClassCastException (getClass().getName()), ArrayIndexOutOfBoundsException
 * (getClass().getName()), excecao personalizada com getMessage, throw em
 * metodo aninhado (3 niveis), finally com e sem excecao (com contador),
 * catch multiplo especifica->generica e re-throw.
 */
class SaldoInsuficienteException extends Exception {
    SaldoInsuficienteException(String msg) {
        super(msg);
    }
}

// Classes auxiliares apenas para provocar ClassCastException.
class Cao {
}

class Gato {
}

public class T10_Excecoes {

    // Lanca em 3 niveis de aninhamento.
    static void nivel3(int divisor) {
        int r = 10 / divisor;
        System.out.println("nivel3 r (nao deveria imprimir): " + r);
    }

    static void nivel2(int divisor) {
        nivel3(divisor);
    }

    static void nivel1(int divisor) {
        nivel2(divisor);
    }

    // Metodo que lanca excecao personalizada.
    static void sacar(double saldo, double valor) throws SaldoInsuficienteException {
        if (valor > saldo) {
            throw new SaldoInsuficienteException("Saldo insuficiente para saque de " + valor);
        }
        System.out.println("saque ok, saldo: " + (saldo - valor));
    }

    // Metodo que captura e relanca (re-throw).
    static void relanca() throws SaldoInsuficienteException {
        try {
            sacar(100.0, 500.0);
        } catch (SaldoInsuficienteException e) {
            System.out.println("relanca: capturou e vai relancar: " + e.getMessage());
            throw e;
        }
    }

    public static void main(String[] args) {
        // --- ArithmeticException (getMessage estavel) ---
        try {
            int zero = 0;
            int x = 10 / zero;
            System.out.println("nao deveria: " + x);
        } catch (ArithmeticException e) {
            System.out.println("ArithmeticException msg: " + e.getMessage());
        }

        // --- NullPointerException (getClass().getName()) ---
        try {
            String s = null;
            int n = s.length();
            System.out.println("nao deveria: " + n);
        } catch (NullPointerException e) {
            System.out.println("NullPointerException classe: " + e.getClass().getName());
        }

        // --- ArrayIndexOutOfBoundsException (getClass().getName()) ---
        try {
            int[] v = new int[3];
            int i = 5;
            int y = v[i];
            System.out.println("nao deveria: " + y);
        } catch (ArrayIndexOutOfBoundsException e) {
            System.out.println("ArrayIndexOutOfBoundsException classe: " + e.getClass().getName());
        }

        // --- ClassCastException (getClass().getName()) ---
        try {
            Object o = new Cao();
            Gato g = (Gato) o;
            System.out.println("nao deveria: " + g.toString());
        } catch (ClassCastException e) {
            System.out.println("ClassCastException classe: " + e.getClass().getName());
        }

        // --- Excecao personalizada com getMessage ---
        try {
            sacar(100.0, 250.0);
        } catch (SaldoInsuficienteException e) {
            System.out.println("SaldoInsuficienteException msg: " + e.getMessage());
        }

        // --- throw em metodo aninhado 3 niveis, capturado no main ---
        try {
            nivel1(0);
        } catch (ArithmeticException e) {
            System.out.println("aninhado capturado msg: " + e.getMessage());
        }

        // --- finally executando SEM excecao (com contador) ---
        int contador = 0;
        try {
            contador++;
            System.out.println("try sem excecao, contador: " + contador);
        } catch (Exception e) {
            contador += 100;
        } finally {
            contador += 10;
            System.out.println("finally sem excecao, contador: " + contador);
        }

        // --- finally executando COM excecao (com contador) ---
        int contador2 = 0;
        try {
            contador2++;
            int z = 1 / 0;
            System.out.println("nao deveria: " + z);
        } catch (ArithmeticException e) {
            contador2 += 100;
            System.out.println("catch com excecao, contador: " + contador2);
        } finally {
            contador2 += 10;
            System.out.println("finally com excecao, contador: " + contador2);
        }

        // --- catch multiplo especifica -> generica ---
        try {
            Object o = "texto";
            Gato g = (Gato) o; // ClassCastException
            System.out.println("nao deveria: " + g.toString());
        } catch (ClassCastException e) {
            System.out.println("catch especifico ClassCastException");
        } catch (RuntimeException e) {
            System.out.println("catch generico RuntimeException");
        }

        // --- re-throw capturado acima ---
        try {
            relanca();
        } catch (SaldoInsuficienteException e) {
            System.out.println("re-throw capturado no main: " + e.getMessage());
        }

        System.out.println("fim dos testes de excecao");
    }
}
