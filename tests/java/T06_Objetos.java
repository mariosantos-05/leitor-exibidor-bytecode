/*
 * T06_Objetos.java
 * Classe com campos de todos os tipos primitivos mais String e uma
 * referencia, construtores sobrecarregados, this(...), getters/setters,
 * objeto como parametro e retorno, comparacao == entre referencias e
 * atribuicao/teste de null.
 */
class Endereco {
    String rua;
    int numero;

    Endereco(String rua, int numero) {
        this.rua = rua;
        this.numero = numero;
    }

    String texto() {
        return rua + ", " + numero;
    }
}

class Pessoa {
    boolean ativo;
    byte idadeByte;
    char inicial;
    short alturaCm;
    int id;
    long matricula;
    float peso;
    double saldo;
    String nome;
    Endereco endereco;

    // Construtor vazio.
    Pessoa() {
        this("SemNome", 0);
    }

    // Construtor que delega com this(...).
    Pessoa(String nome, int id) {
        this.nome = nome;
        this.id = id;
        this.ativo = true;
        this.idadeByte = 30;
        this.inicial = 'X';
        this.alturaCm = 175;
        this.matricula = 20260001L;
        this.peso = 70.5f;
        this.saldo = 1500.25;
        this.endereco = new Endereco("Rua A", 10);
    }

    // Construtor completo.
    Pessoa(String nome, int id, long matricula, double saldo, boolean ativo) {
        this(nome, id);
        this.matricula = matricula;
        this.saldo = saldo;
        this.ativo = ativo;
    }

    // Getters e setters.
    String getNome() {
        return nome;
    }

    void setNome(String nome) {
        this.nome = nome;
    }

    long getMatricula() {
        return matricula;
    }

    void setMatricula(long matricula) {
        this.matricula = matricula;
    }

    double getSaldo() {
        return saldo;
    }

    void setSaldo(double saldo) {
        this.saldo = saldo;
    }

    boolean isAtivo() {
        return ativo;
    }

    Endereco getEndereco() {
        return endereco;
    }
}

public class T06_Objetos {

    // Objeto como parametro: altera um campo.
    static void aumentaSaldo(Pessoa p, double delta) {
        p.setSaldo(p.getSaldo() + delta);
    }

    // Objeto como retorno: devolve a mesma referencia.
    static Pessoa identidade(Pessoa p) {
        return p;
    }

    // Objeto como retorno: devolve um novo objeto.
    static Pessoa copia(Pessoa p) {
        return new Pessoa(p.getNome(), p.id);
    }

    public static void main(String[] args) {
        Pessoa p1 = new Pessoa("Ana", 1, 123456789L, 2500.75, true);
        System.out.println("p1.nome: " + p1.getNome());
        System.out.println("p1.id: " + p1.id);
        System.out.println("p1.matricula: " + p1.getMatricula());
        System.out.println("p1.saldo: " + p1.getSaldo());
        System.out.println("p1.ativo: " + p1.isAtivo());
        System.out.println("p1.idadeByte: " + p1.idadeByte);
        System.out.println("p1.inicial: " + p1.inicial);
        System.out.println("p1.alturaCm: " + p1.alturaCm);
        System.out.println("p1.peso: " + p1.peso);
        System.out.println("p1.endereco: " + p1.getEndereco().texto());

        // Construtor sobrecarregado (vazio, delega a this(...)).
        Pessoa vazia = new Pessoa();
        System.out.println("vazia.nome: " + vazia.getNome());
        System.out.println("vazia.id: " + vazia.id);
        System.out.println("vazia.ativo: " + vazia.isAtivo());

        // Setter altera valor.
        p1.setNome("Ana Maria");
        p1.setMatricula(987654321L);
        p1.setSaldo(3000.0);
        System.out.println("p1 apos setters: " + p1.getNome() + " " + p1.getMatricula() + " " + p1.getSaldo());

        // Objeto como parametro.
        Pessoa p2 = new Pessoa("Bob", 2);
        System.out.println("p2.saldo antes: " + p2.getSaldo());
        aumentaSaldo(p2, 99.5);
        System.out.println("p2.saldo depois: " + p2.getSaldo());

        // Objeto como retorno (mesma referencia vs novo objeto).
        Pessoa mesmo = identidade(p1);
        System.out.println("identidade == p1: " + (mesmo == p1));
        Pessoa novo = copia(p1);
        System.out.println("copia == p1: " + (novo == p1));
        System.out.println("copia.nome: " + novo.getNome());

        // Comparacao == entre referencias.
        Pessoa p3 = p1;
        System.out.println("p3 == p1: " + (p3 == p1));
        System.out.println("p2 == p1: " + (p2 == p1));

        // Atribuicao null e teste == null.
        Pessoa nula = null;
        System.out.println("nula == null: " + (nula == null));
        nula = p2;
        System.out.println("nula apos atribuir == null: " + (nula == null));
        System.out.println("nula == p2: " + (nula == p2));
    }
}
