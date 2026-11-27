# Controle do robo

1. Grave o projeto na TTGO LoRa32 V1.
2. Conecte o celular ou computador ao Wi-Fi `Robo-Controle`, senha `robo12345`.
3. Abra `http://192.168.4.1` no navegador. O OLED mostra o IP e os valores
   atuais dos quatro eixos, atualizados ate dez vezes por segundo.

A senha e o nome da rede podem ser alterados em `src/RobotControl.cpp`. Troque a
senha antes de usar o robo em um ambiente compartilhado: quem estiver conectado
a rede pode controlar o robo. A rede nao fornece acesso a internet.

A pagina envia o estado completo a cada 50 ms e tambem ao mudar um controle.
Os eixos variam de -100 a 100; valores positivos indicam direita e cima. Os
botoes A, B, X e Y sao bits da mascara `buttons`, definidos em `RobotControl.h`.
Somente um cliente WebSocket controla o robo por vez, na porta 81; outros sao
recusados. A pagina reconecta automaticamente.

`onControlUpdate` em `src/main.cpp` recebe cada pacote valido. Na desconexao ou
apos 500 ms sem pacotes validos, recebe um estado neutro e a conexao e encerrada.
O exemplo apenas imprime os dados na serial a 115200 baud; nao aciona motores.
Ao integrar motores, implemente tambem uma parada de seguranca independente para
o caso de travamento ou reinicio do ESP32: o timeout depende do `loop()` rodar.
