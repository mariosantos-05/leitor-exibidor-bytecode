/*
 * T07_Heranca.java
 * Heranca: classe abstrata Animal (campo protegido, metodo abstrato
 * falar(), metodo concreto descricao()), subclasses Cachorro/Gato com
 * override, super.metodo()/super(...), campo com mesmo nome na mae e na
 * filha (shadowing), array Animal[] polimorfico, interface Falante
 * implementada por duas classes (chamada via variavel de interface),
 * instanceof e casts, e toString() sobrescrito.
 */
interface Falante {
    String voz();
}

abstract class Animal {
    protected String nome; // campo que sera "escondido" na subclasse
    protected int patas;

    Animal(String nome, int patas) {
        this.nome = nome;
        this.patas = patas;
    }

    abstract String falar();

    String descricao() {
        return nome + " com " + patas + " patas";
    }

    public String toString() {
        return "Animal(" + nome + ")";
    }
}

class Cachorro extends Animal {
    protected String nome; // shadowing do campo da superclasse

    Cachorro(String nome) {
        super(nome, 4); // super(...) no construtor
        this.nome = "Cao:" + nome;
    }

    String falar() {
        return "Au au";
    }

    String descricao() {
        return "Cachorro: " + super.descricao(); // super.metodo()
    }

    public String toString() {
        return "Cachorro[" + nome + "]";
    }
}

class Gato extends Animal {
    Gato(String nome) {
        super(nome, 4);
    }

    String falar() {
        return "Miau";
    }

    String descricao() {
        return "Gato: " + super.descricao();
    }

    public String toString() {
        return "Gato[" + super.nome + "]";
    }
}

class Papagaio extends Animal implements Falante {
    Papagaio(String nome) {
        super(nome, 2);
    }

    String falar() {
        return "Ola";
    }

    public String voz() {
        return "Curupaco";
    }
}

class Robo implements Falante {
    public String voz() {
        return "Bip bip";
    }
}

public class T07_Heranca {

    public static void main(String[] args) {
        Cachorro cachorro = new Cachorro("Rex");
        Gato gato = new Gato("Mimi");
        Papagaio papagaio = new Papagaio("Loro");

        // Metodos sobrescritos.
        System.out.println("cachorro.falar: " + cachorro.falar());
        System.out.println("gato.falar: " + gato.falar());
        System.out.println("cachorro.descricao: " + cachorro.descricao());
        System.out.println("gato.descricao: " + gato.descricao());

        // Field shadowing: ambos os campos acessiveis via cast.
        System.out.println("Animal.nome (mae): " + ((Animal) cachorro).nome);
        System.out.println("Cachorro.nome (filha): " + ((Cachorro) cachorro).nome);

        // Array Animal[] iterado polimorficamente.
        Animal[] animais = new Animal[3];
        animais[0] = cachorro;
        animais[1] = gato;
        animais[2] = papagaio;
        for (int i = 0; i < animais.length; i++) {
            System.out.println("animal[" + i + "] falar/descricao: "
                    + animais[i].falar() + " / " + animais[i].descricao());
        }

        // Interface Falante chamada polimorficamente.
        Falante f1 = papagaio;
        Falante f2 = new Robo();
        System.out.println("interface f1.voz: " + f1.voz());
        System.out.println("interface f2.voz: " + f2.voz());

        // instanceof: positivo, negativo e interface.
        System.out.println("cachorro instanceof Animal: " + (cachorro instanceof Animal));
        Animal outroAnimal = gato;
        System.out.println("animal(gato) instanceof Cachorro: " + (outroAnimal instanceof Cachorro));
        System.out.println("papagaio instanceof Falante: " + (papagaio instanceof Falante));
        System.out.println("gato instanceof Falante: " + (gato instanceof Falante));

        // Cast valido.
        Animal ref = cachorro;
        Cachorro viaCast = (Cachorro) ref;
        System.out.println("cast valido falar: " + viaCast.falar());

        // toString() sobrescrito em println(obj) e em concatenacao.
        System.out.println(cachorro);
        System.out.println(gato);
        System.out.println("concatenacao toString: " + cachorro + " e " + gato);

        // getClass().getName() de objetos de usuario.
        System.out.println("classe cachorro: " + cachorro.getClass().getName());
        System.out.println("classe gato: " + gato.getClass().getName());
    }
}
