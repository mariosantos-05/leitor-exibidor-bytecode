/*
 * T09_Strings.java
 * Strings: literais, concatenacao com todos os tipos, length, charAt,
 * equals vs ==, substring, indexOf, toUpperCase/toLowerCase, compareTo,
 * hashCode, StringBuilder (append encadeado e reverse),
 * new String(char[]) e concat.
 */
class Coisa {
    public String toString() {
        return "Coisa!";
    }
}

public class T09_Strings {

    public static void main(String[] args) {
        String s = "abcde";
        System.out.println("literal: " + s);

        // Concatenacao com todos os tipos primitivos, null e objeto.
        Coisa obj = new Coisa();
        System.out.println("concat tipos: " + "x=" + 1 + " " + 2.5 + " " + 'c' + " "
                + true + " " + null + " " + obj);

        // length e charAt.
        System.out.println("length: " + s.length());
        System.out.println("charAt(0): " + s.charAt(0));
        System.out.println("charAt(4): " + s.charAt(4));

        // equals vs == entre literais iguais.
        String a = "abc";
        String b = "abc";
        System.out.println("literal a==b: " + (a == b));
        String c = new String(new char[]{'a', 'b', 'c'});
        System.out.println("novo a==c: " + (a == c));
        System.out.println("novo a.equals(c): " + a.equals(c));

        // substring.
        System.out.println("substring(2): " + s.substring(2));
        System.out.println("substring(2,5): " + s.substring(2, 5));

        // indexOf.
        System.out.println("indexOf('a'): " + s.indexOf('a'));
        System.out.println("indexOf('e'): " + s.indexOf('e'));
        System.out.println("indexOf('z'): " + s.indexOf('z'));

        // isEmpty.
        String vazia = "";
        System.out.println("isEmpty vazia: " + vazia.isEmpty());
        System.out.println("isEmpty abc: " + a.isEmpty());

        // toUpperCase / toLowerCase.
        System.out.println("toUpperCase: " + s.toUpperCase());
        System.out.println("toLowerCase: " + "HELLO".toLowerCase());

        // compareTo: menor, igual, maior.
        System.out.println("compareTo apple/banana: " + "apple".compareTo("banana"));
        System.out.println("compareTo abc/abc: " + "abc".compareTo("abc"));
        System.out.println("compareTo banana/apple: " + "banana".compareTo("apple"));

        // hashCode.
        System.out.println("hashCode abc: " + "abc".hashCode());

        // concat.
        System.out.println("concat: " + "foo".concat("bar"));

        // StringBuilder: append encadeado de varios tipos.
        StringBuilder sb = new StringBuilder();
        sb.append("a").append(1).append(2.5).append('c').append(true).append(10L);
        System.out.println("StringBuilder: " + sb.toString());
        System.out.println("StringBuilder length: " + sb.length());

        // StringBuilder reverse.
        StringBuilder sb2 = new StringBuilder("abcde");
        sb2.reverse();
        System.out.println("reverse abcde: " + sb2.toString());

        // StringBuffer (variante sincronizada) com append e reverse.
        StringBuffer sbf = new StringBuffer();
        sbf.append("xy").append(42);
        System.out.println("StringBuffer: " + sbf.toString());
        sbf.reverse();
        System.out.println("StringBuffer reverse: " + sbf.toString());

        // new String(char[]).
        char[] chars = {'O', 'l', 'a'};
        String nova = new String(chars);
        System.out.println("new String(char[]): " + nova);
        System.out.println("nova.equals(Ola): " + nova.equals("Ola"));
    }
}
