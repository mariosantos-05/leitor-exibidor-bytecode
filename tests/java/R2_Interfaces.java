interface Forma {
    double area();
    default String desc() {
        return "area " + area();
    }
    default String tipo() {
        return "forma";
    }
    static Forma unit() {
        return new Quad(1.0);
    }
}

interface Volumen extends Forma {
    double volume();
    default String desc() {
        return "volume " + volume() + " e area " + area();
    }
}

class Quad implements Forma {
    private final double lado;
    Quad(double lado) { this.lado = lado; }
    public double area() { return lado * lado; }
}

class Cubo implements Volumen {
    private final double lado;
    Cubo(double lado) { this.lado = lado; }
    public double area() { return 6.0 * lado * lado; }
    public double volume() { return lado * lado * lado; }
}

public class R2_Interfaces {
    public static void main(String[] args) {
        Forma f = new Quad(2.0);
        System.out.println(f.desc());
        System.out.println(f.area());
        System.out.println(f.tipo());

        Forma u = Forma.unit();
        System.out.println(u.desc());
        System.out.println(u instanceof Quad);

        Volumen c = new Cubo(2.0);
        System.out.println(c.desc());
        System.out.println(c.tipo());

        Forma[] formas = {new Quad(1.0), new Cubo(1.0)};
        for (Forma x : formas) {
            System.out.println(x.desc());
        }
    }
}
