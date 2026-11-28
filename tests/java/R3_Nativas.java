public class R3_Nativas {
    public static void main(String[] args) {
        System.out.println(String.valueOf(42));
        System.out.println(String.valueOf(-7));
        System.out.println(String.valueOf(123456789012345L));
        System.out.println(String.valueOf(2.5f));
        System.out.println(String.valueOf(0.1f));
        System.out.println(String.valueOf(3.14159));
        System.out.println(String.valueOf('A'));
        System.out.println(String.valueOf(true));
        System.out.println(String.valueOf(false));
        char[] cs = {'j', 'a', 'v', 'a'};
        System.out.println(String.valueOf(cs));
        System.out.println(String.valueOf((Object) null));
        Object o = "obj";
        System.out.println(String.valueOf(o));

        System.out.println(Math.round(2.5));
        System.out.println(Math.round(-2.5));
        System.out.println(Math.round(-0.5));
        System.out.println(Math.round(0.0));
        System.out.println(Math.round(3.6f));
        System.out.println(Math.round(-2.5f));
        System.out.println(Math.round(-0.5f));
        long big = Math.round(1.0e18);
        System.out.println(big);
    }
}
