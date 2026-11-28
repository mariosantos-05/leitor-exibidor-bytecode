public class R1_ArrayClone {
    public static void main(String[] args) {
        int[] x = {1, 2, 3, 4, 5};
        int[] y = x.clone();
        y[0] = 99;
        System.out.println(x[0]);
        System.out.println(y[0]);
        System.out.println(x.length == y.length);
        System.out.println(x.equals(x));
        System.out.println(y.equals(x));
        System.out.println(x.getClass().getName());
        System.out.println(x.getClass() == y.getClass());

        String[] nomes = {"ana", "bia"};
        String[] copia = nomes.clone();
        copia[1] = "carlos";
        System.out.println(nomes[1] + "/" + copia[1]);
        System.out.println(copia.getClass().getName());
        System.out.println(nomes.getClass() == copia.getClass());

        int[][] m = {{1, 2}, {3, 4}};
        int[][] mc = m.clone();
        System.out.println(mc[0] == m[0]);
        System.out.println(mc.getClass().getName());
        mc[0] = new int[]{9, 9};
        System.out.println(m[0][0]);

        long[] ls = {7L, 8L};
        long[] lc = ls.clone();
        System.out.println(lc[0] + lc[1]);

        char[] cs = {'o', 'i'};
        char[] cc = cs.clone();
        System.out.println(new String(cc));

        System.out.println(x.hashCode() == x.hashCode());
        System.out.println(x.toString().charAt(0) == '['
                && x.toString().charAt(1) == 'I'
                && x.toString().charAt(2) == '@');
    }
}
