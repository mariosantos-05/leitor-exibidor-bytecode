public class R4_ClasseInterna {
    private final String nome;
    public R4_ClasseInterna(String nome) { this.nome = nome; }

    class Interna {
        private final int n;
        Interna(int n) { this.n = n; }
        String mostra() {
            return nome + "/" + n + " de " + R4_ClasseInterna.this.nome;
        }
    }

    Interna cria(int n) {
        return new Interna(n);
    }

    public static void main(String[] args) {
        R4_ClasseInterna e = new R4_ClasseInterna("externa");
        Interna i = e.new Interna(5);
        System.out.println(i.mostra());
        Interna i2 = e.cria(7);
        System.out.println(i2.mostra());
        System.out.println(i.getClass().getName());
        System.out.println(i.getClass() == i2.getClass());
    }
}
