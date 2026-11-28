enum Cor {
    VERMELHO("vermelho"), VERDE("verde"), AZUL("azul");

    private final String pt;

    Cor(String pt) { this.pt = pt; }

    String portugues() { return pt; }
}

public class R5_EnumBoxing {
    static String nomeDoDia(Cor c) {
        switch (c) {
            case VERMELHO: return "V";
            case VERDE: return "G";
            case AZUL: return "A";
            default: return "?";
        }
    }

    public static void main(String[] args) {
        for (Cor c : Cor.values()) {
            System.out.println(c.name() + " " + c.ordinal() + " " + c.portugues());
        }
        System.out.println(Cor.valueOf("VERDE").ordinal());
        System.out.println(Cor.VERMELHO.compareTo(Cor.AZUL));
        System.out.println(Cor.VERMELHO.compareTo(Cor.VERMELHO));
        System.out.println(Cor.AZUL.compareTo(Cor.VERDE));
        System.out.println(Cor.VERMELHO.equals(Cor.VERMELHO));
        System.out.println(Cor.VERMELHO.equals(Cor.AZUL));
        System.out.println(Cor.VERMELHO.toString());
        System.out.println(Cor.VERDE);
        System.out.println("cor: " + Cor.AZUL);
        System.out.println(nomeDoDia(Cor.VERMELHO));
        System.out.println(nomeDoDia(Cor.VERDE));
        System.out.println(nomeDoDia(Cor.AZUL));

        Integer i = 5;
        int j = i + 1;
        System.out.println(j);
        System.out.println(i.toString());
        System.out.println(Integer.toString(42));
        System.out.println(i.equals(5));
        System.out.println(i.equals(6));
        System.out.println(i.hashCode());
        Integer k = 7;
        System.out.println(i.compareTo(k));
        System.out.println(k.compareTo(i));
        System.out.println(Integer.parseInt("123") + 1);
        System.out.println(String.valueOf(i));

        Character ch = 'x';
        char c2 = ch;
        System.out.println(c2);
        System.out.println(ch);
        System.out.println(Character.isDigit('7'));
        System.out.println(Character.isDigit('a'));
        System.out.println(Character.isLetter('a'));
        System.out.println(Character.isLetter('9'));
        System.out.println(Character.toUpperCase('q'));

        Boolean b = true;
        boolean bv = b;
        System.out.println(bv);
        System.out.println(b);
        System.out.println(b.equals(Boolean.TRUE));
        System.out.println(Boolean.valueOf(false).booleanValue());
    }
}
