/*
 * T04_Controle.java
 * Estruturas de controle: if/else encadeados, while, do-while, for
 * aninhado, break/continue rotulados, switch denso (tableswitch),
 * switch esparso com negativos (lookupswitch) e operador ternario.
 */
public class T04_Controle {

    public static void main(String[] args) {
        // --- if / else if / else encadeado ---
        int nota = 75;
        if (nota >= 90) {
            System.out.println("conceito: A");
        } else if (nota >= 80) {
            System.out.println("conceito: B");
        } else if (nota >= 70) {
            System.out.println("conceito: C");
        } else {
            System.out.println("conceito: D");
        }

        // --- while ---
        int w = 0;
        int somaW = 0;
        while (w < 5) {
            somaW += w;
            w++;
        }
        System.out.println("while soma 0..4: " + somaW);

        // --- do-while ---
        int dw = 10;
        int cont = 0;
        do {
            cont++;
            dw--;
        } while (dw > 7);
        System.out.println("do-while iteracoes: " + cont);

        // --- for aninhado ---
        int total = 0;
        for (int i = 1; i <= 3; i++) {
            for (int j = 1; j <= 3; j++) {
                total += i * j;
            }
        }
        System.out.println("for aninhado total: " + total);

        // --- break/continue rotulados ---
        int achado = -1;
        externo:
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 5; j++) {
                if (i * j == 6) {
                    achado = i * 10 + j;
                    break externo;
                }
            }
        }
        System.out.println("break rotulado achado: " + achado);

        int somaImpar = 0;
        busca:
        for (int i = 0; i < 10; i++) {
            if (i % 2 == 0) {
                continue busca;
            }
            if (i > 7) {
                break busca;
            }
            somaImpar += i;
        }
        System.out.println("continue/break rotulado soma: " + somaImpar);

        // --- switch denso 0..9 (tableswitch) com default ---
        for (int d = -1; d <= 10; d++) {
            String nome;
            switch (d) {
                case 0: nome = "zero"; break;
                case 1: nome = "um"; break;
                case 2: nome = "dois"; break;
                case 3: nome = "tres"; break;
                case 4: nome = "quatro"; break;
                case 5: nome = "cinco"; break;
                case 6: nome = "seis"; break;
                case 7: nome = "sete"; break;
                case 8: nome = "oito"; break;
                case 9: nome = "nove"; break;
                default: nome = "fora";
            }
            System.out.println("switch denso " + d + ": " + nome);
        }

        // --- switch esparso com negativos (lookupswitch) ---
        int[] casos = {-5, 3, 100, 1000, 0, -1};
        for (int idx = 0; idx < casos.length; idx++) {
            int chave = casos[idx];
            String r;
            switch (chave) {
                case -5: r = "menos cinco"; break;
                case 3: r = "tres"; break;
                case 100: r = "cem"; break;
                case 1000: r = "mil"; break;
                default: r = "default";
            }
            System.out.println("switch esparso " + chave + ": " + r);
        }

        // --- operador ternario ---
        int x = 15;
        String paridade = (x % 2 == 0) ? "par" : "impar";
        int maior = (x > 10) ? x : 10;
        System.out.println("ternario paridade: " + paridade);
        System.out.println("ternario maior: " + maior);
    }
}
