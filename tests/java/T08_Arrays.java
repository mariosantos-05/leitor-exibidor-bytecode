/*
 * T08_Arrays.java
 * Arrays de todos os tipos primitivos com valores-limite, String[] com
 * loop, array de objetos, matrizes retangulares e irregulares,
 * int[3][4][5] (multianewarray), arraylength, copia manual, bubble sort,
 * soma de matriz e array passado a metodo static.
 */
class Item {
    int codigo;
    String rotulo;

    Item(int codigo, String rotulo) {
        this.codigo = codigo;
        this.rotulo = rotulo;
    }
}

public class T08_Arrays {

    // Array como parametro de metodo static.
    static int soma(int[] a) {
        int s = 0;
        for (int i = 0; i < a.length; i++) {
            s += a[i];
        }
        return s;
    }

    static int somaMatriz(int[][] m) {
        int s = 0;
        for (int i = 0; i < m.length; i++) {
            for (int j = 0; j < m[i].length; j++) {
                s += m[i][j];
            }
        }
        return s;
    }

    static void bubbleSort(int[] a) {
        for (int i = 0; i < a.length - 1; i++) {
            for (int j = 0; j < a.length - 1 - i; j++) {
                if (a[j] > a[j + 1]) {
                    int tmp = a[j];
                    a[j] = a[j + 1];
                    a[j + 1] = tmp;
                }
            }
        }
    }

    public static void main(String[] args) {
        // --- boolean[] ---
        boolean[] vb = new boolean[3];
        vb[0] = true;
        vb[1] = false;
        vb[2] = true;
        System.out.println("boolean[0..2]: " + vb[0] + " " + vb[1] + " " + vb[2]);

        // --- byte[] com limites ---
        byte[] by = new byte[3];
        by[0] = 127;
        by[1] = -128;
        by[2] = 0;
        System.out.println("byte 127/-128/0: " + by[0] + " " + by[1] + " " + by[2]);

        // --- char[] ---
        char[] vc = new char[3];
        vc[0] = 'A';
        vc[1] = (char) ('A' + 1);
        vc[2] = 'Z';
        System.out.println("char: " + vc[0] + " " + vc[1] + " " + vc[2]);

        // --- short[] com limite ---
        short[] vs = new short[2];
        vs[0] = -32768;
        vs[1] = 32767;
        System.out.println("short: " + vs[0] + " " + vs[1]);

        // --- int[] ---
        int[] vi = new int[4];
        vi[0] = 10;
        vi[1] = -20;
        vi[2] = 30;
        vi[3] = 40;
        System.out.println("int: " + vi[0] + " " + vi[1] + " " + vi[2] + " " + vi[3]);
        System.out.println("int length: " + vi.length);

        // --- long[] ---
        long[] vl = new long[2];
        vl[0] = 9223372036854775807L;
        vl[1] = -9223372036854775808L;
        System.out.println("long: " + vl[0] + " " + vl[1]);

        // --- float[] ---
        float[] vf = new float[2];
        vf[0] = 1.5f;
        vf[1] = -0.25f;
        System.out.println("float: " + vf[0] + " " + vf[1]);

        // --- double[] ---
        double[] vd = new double[2];
        vd[0] = 3.14159;
        vd[1] = 2.71828;
        System.out.println("double: " + vd[0] + " " + vd[1]);

        // --- String[] com loop ---
        String[] nomes = {"Ana", "Bob", "Caio"};
        for (int i = 0; i < nomes.length; i++) {
            System.out.println("nome[" + i + "]: " + nomes[i]);
        }

        // --- array de objetos ---
        Item[] itens = new Item[2];
        itens[0] = new Item(7, "sete");
        itens[1] = new Item(9, "nove");
        System.out.println("array de objetos length: " + itens.length);
        System.out.println("itens[0]: " + itens[0].codigo + " " + itens[0].rotulo);
        System.out.println("itens[1]: " + itens[1].codigo + " " + itens[1].rotulo);

        // --- int[][] retangular ---
        int[][] mat = new int[2][3];
        int cont = 1;
        for (int i = 0; i < mat.length; i++) {
            for (int j = 0; j < mat[i].length; j++) {
                mat[i][j] = cont++;
            }
        }
        System.out.println("matriz 2x3 soma: " + somaMatriz(mat));
        System.out.println("matriz[0][2]: " + mat[0][2] + " matriz[1][0]: " + mat[1][0]);

        // --- int[][] irregular ---
        int[][] irr = new int[3][];
        irr[0] = new int[1];
        irr[1] = new int[3];
        irr[2] = new int[2];
        irr[0][0] = 5;
        irr[1][0] = 6;
        irr[1][1] = 7;
        irr[1][2] = 8;
        irr[2][0] = 9;
        irr[2][1] = 10;
        for (int i = 0; i < irr.length; i++) {
            System.out.println("irregular linha " + i + " length: " + irr[i].length);
        }
        System.out.println("irregular soma: " + somaMatriz(irr));

        // --- int[3][4][5] (multianewarray) ---
        int[][][] cubo = new int[3][4][5];
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 4; j++) {
                for (int k = 0; k < 5; k++) {
                    cubo[i][j][k] = i + j + k;
                }
            }
        }
        System.out.println("cubo dims: " + cubo.length + " " + cubo[0].length + " " + cubo[0][0].length);
        System.out.println("cubo[2][3][4]: " + cubo[2][3][4]);

        // --- copia manual elemento a elemento ---
        int[] orig = {3, 1, 4, 1, 5, 9, 2, 6};
        int[] copia = new int[orig.length];
        for (int i = 0; i < orig.length; i++) {
            copia[i] = orig[i];
        }
        System.out.println("copia soma: " + soma(copia) + " copia[5]: " + copia[5]);

        // --- bubble sort em int[] ---
        bubbleSort(vi);
        System.out.println("vi ordenado: " + vi[0] + " " + vi[1] + " " + vi[2] + " " + vi[3]);
        bubbleSort(orig);
        System.out.println("orig ordenado: " + orig[0] + " " + orig[1] + " " + orig[2] + " " + orig[3]
                + " " + orig[4] + " " + orig[5] + " " + orig[6] + " " + orig[7]);

        // --- array passado como parametro static ---
        int[] paraSomar = {100, 200, 300};
        System.out.println("soma parametro: " + soma(paraSomar));
    }
}
