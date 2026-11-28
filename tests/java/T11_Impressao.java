/*
 * T11_Impressao.java
 * Impressao: print vs println (sem quebrar linha), println() vazio,
 * todos os tipos primitivos, floats/doubles de validacao de formatacao,
 * println(char), println(char[]) e println((Object)null).
 */
public class T11_Impressao {

    public static void main(String[] args) {
        // --- print vs println (sem quebrar linha) ---
        System.out.print("a");
        System.out.print("b");
        System.out.println();

        // --- println() vazio ---
        System.out.println("antes do vazio");
        System.out.println();
        System.out.println("depois do vazio");

        // --- Tipos primitivos (print do rotulo + println do valor) ---
        int i = 42;
        System.out.print("int: ");
        System.out.println(i);
        long l = 1234567890123L;
        System.out.print("long: ");
        System.out.println(l);
        double d = 3.5;
        System.out.print("double: ");
        System.out.println(d);
        float f = 2.5f;
        System.out.print("float: ");
        System.out.println(f);
        boolean bool = true;
        System.out.print("boolean: ");
        System.out.println(bool);
        char ch = 'Z';
        System.out.print("char: ");
        System.out.println(ch);
        byte by = -5;
        System.out.print("byte: ");
        System.out.println(by);
        short sh = 300;
        System.out.print("short: ");
        System.out.println(sh);

        // --- Floats de validacao ---
        System.out.print("1.0f = ");
        System.out.println(1.0f);
        System.out.print("0.1f = ");
        System.out.println(0.1f);
        System.out.print("3.14159f = ");
        System.out.println(3.14159f);
        System.out.print("1e7f = ");
        System.out.println(1e7f);
        System.out.print("1.0E-4f = ");
        System.out.println(1.0E-4f);
        System.out.print("100.0/3 = ");
        System.out.println(100.0 / 3);
        System.out.print("Float.MAX_VALUE = ");
        System.out.println(Float.MAX_VALUE);
        System.out.print("-0.0 = ");
        System.out.println(-0.0);
        System.out.print("0.001f = ");
        System.out.println(0.001f);
        System.out.print("123456.789f = ");
        System.out.println(123456.789f);
        System.out.print("1.23e-5 = ");
        System.out.println(1.23e-5);

        // --- println(char) imprimindo caractere ---
        System.out.print("char direto: ");
        System.out.println('Q');

        // --- println(char[]) ---
        char[] arrayChars = {'H', 'i', ' ', 't', 'e', 's', 't'};
        System.out.print("char[]: ");
        System.out.println(arrayChars);

        // --- println(boolean) ---
        System.out.print("println(true): ");
        System.out.println(true);
        System.out.print("println(false): ");
        System.out.println(false);

        // --- println((Object)null) ---
        System.out.print("Object null: ");
        System.out.println((Object) null);
    }
}
