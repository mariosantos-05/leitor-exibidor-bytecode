public class R6_Autoboxing {
    public static void main(String[] args) {
        // Long
        Long l = 123456789012345L;
        System.out.println(l.longValue());
        System.out.println(l.toString());
        System.out.println(l.equals(123456789012345L));
        System.out.println(l.equals(1L));

        // Double
        Double d = 2.5;
        System.out.println(d.doubleValue());
        System.out.println(d.toString());
        System.out.println(d.equals(2.5));
        System.out.println(d.equals(1.5));

        // Float
        Float g = 1.5f;
        System.out.println(g.floatValue());
        System.out.println(g.toString());
        System.out.println(g.equals(1.5f));
        System.out.println(g.equals(2.5f));

        // Short
        Short s = 300;
        System.out.println(s.shortValue());
        System.out.println(s.toString());
        System.out.println(s.equals((short) 300));
        System.out.println(s.equals((short) 301));

        // Byte
        Byte b = 7;
        System.out.println(b.byteValue());
        System.out.println(b.toString());
        System.out.println(b.equals((byte) 7));
        System.out.println(b.equals((byte) 8));

        // Integer/Character/Boolean (já existentes) no mesmo autoboxing
        Integer i = 5;
        System.out.println(i.intValue() + 1);
        Character c = 'q';
        System.out.println(c.charValue());
        Boolean bo = true;
        System.out.println(bo.booleanValue());

        // println direto (toString via println(Object))
        System.out.println(l);
        System.out.println(d);
        System.out.println(g);
        System.out.println(s);
        System.out.println(b);

        // String.toCharArray
        char[] cs = "java".toCharArray();
        System.out.println(cs.length);
        System.out.println(new String(cs));
        System.out.println(cs[0] + " " + cs[3]);
    }
}
