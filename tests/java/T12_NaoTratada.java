/*
 * T12_NaoTratada.java
 * Excecao NAO capturada: imprime "antes" em stdout e depois lanca
 * ArithmeticException (divisao por zero fora de try). O processo deve
 * terminar com codigo 1 e escrever em stderr a primeira linha
 * "Exception in thread \"main\" java.lang.ArithmeticException: / by zero".
 */
public class T12_NaoTratada {

    public static void main(String[] args) {
        System.out.println("antes");
        int zero = 0;
        int x = 1 / zero;
        System.out.println("depois (nao deve imprimir): " + x);
    }
}
