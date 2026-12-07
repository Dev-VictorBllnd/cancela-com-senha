#include <Keypad.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


// ===== LCD I2C =====


LiquidCrystal_I2C lcd(0x27, 16, 2);


// ===== PINOS =====


// Sensores infravermelhos
#define IR_ENTRADA 10
#define IR_SAIDA 11


// LEDs
#define LED_VERDE 12
#define LED_VERMELHO 13


// Servo
#define SERVO_PIN A0


// Buzzer
#define BUZZER_PIN A1


// ===== CONFIGURACAO DOS SENSORES =====


const int SENSOR_ATIVO = LOW;


// ===== TECLADO 4X4 =====


const byte LINHAS = 4;
const byte COLUNAS = 4;


char teclas[LINHAS][COLUNAS] = {
  {'1', '2', '3', 'X'},
  {'4', '5', '6', 'X'},
  {'7', '8', '9', 'X'},
  {'*', '0', '#', 'X'}
};


byte pinosLinhas[LINHAS] = {9, 8, 7, 6};
byte pinosColunas[COLUNAS] = {5, 4, 3, 2};


Keypad teclado = Keypad(
  makeKeymap(teclas),
  pinosLinhas,
  pinosColunas,
  LINHAS,
  COLUNAS
);


// ===== SERVO =====


Servo cancela;


const int PORTAO_FECHADO = 10;
const int PORTAO_ABERTO = 80;


bool servoConectado = false;


// ===== SENHA =====


String senhaCorreta = "1234";
String senhaDigitada = "";


// ===== SEGURANCA =====


int tentativasInvalidas = 0;


bool tecladoBloqueado = false;


unsigned long inicioBloqueio = 0;


const unsigned long TEMPO_BLOQUEIO = 30000;


// ===== CONTROLE =====


bool portaoAberto = false;
bool veiculoDetectado = false;


unsigned long tempoAbertura = 0;
unsigned long ultimaDeteccao = 0;


const unsigned long TEMPO_MAXIMO = 10000;
const unsigned long TEMPO_FECHAMENTO = 1500;


// ===== CONTROLE DO SERVO =====


// Conecta o servo, movimenta e desliga o sinal
void moverCancela(int angulo) {


  if (!servoConectado) {


    cancela.attach(SERVO_PIN);


    servoConectado = true;


    delay(50);
  }


  cancela.write(angulo);


  // Tempo para completar o movimento
  delay(800);


  // Desliga os pulsos de controle
  cancela.detach();


  servoConectado = false;


  Serial.println("Sinal do servo desligado!");
}


// ===== SONS DO BUZZER =====


void somTecla() {
  tone(BUZZER_PIN, 1000, 60);
}


void somConfirmacao() {


  tone(BUZZER_PIN, 1500, 150);
  delay(180);


  tone(BUZZER_PIN, 2000, 150);
  delay(180);


  noTone(BUZZER_PIN);
}


void somErro() {


  tone(BUZZER_PIN, 300, 500);
  delay(500);


  noTone(BUZZER_PIN);
}


void somPassagem() {


  tone(BUZZER_PIN, 1200, 200);
  delay(220);


  noTone(BUZZER_PIN);
}


void somBloqueio() {


  for (int i = 0; i < 3; i++) {


    tone(BUZZER_PIN, 700, 200);
    delay(250);


    tone(BUZZER_PIN, 1200, 200);
    delay(250);
  }


  noTone(BUZZER_PIN);
}


// ===== TELA INICIAL =====


void telaInicial() {


  lcd.clear();


  lcd.setCursor(0, 0);
  lcd.print("ESTACIONAMENTO");


  lcd.setCursor(0, 1);
  lcd.print("senha:");
}


// ===== MOSTRAR SENHA =====


void mostrarSenha() {


  lcd.setCursor(0, 1);
  lcd.print("Senha:          ");


  lcd.setCursor(6, 1);


  for (int i = 0; i < senhaDigitada.length(); i++) {
    lcd.print("*");
  }
}


// ===== ABRIR PORTAO =====


void abrirPortao() {


  if (!portaoAberto) {


    // Movimentar servo e desligar sinal
    moverCancela(PORTAO_ABERTO);


    digitalWrite(LED_VERDE, HIGH);
    digitalWrite(LED_VERMELHO, LOW);


    portaoAberto = true;
    veiculoDetectado = false;


    tempoAbertura = millis();


    lcd.clear();


    lcd.setCursor(0, 0);
    lcd.print("ACESSO LIBERADO");


    lcd.setCursor(0, 1);
    lcd.print("Portao aberto");


    Serial.println("Portao aberto!");


    somConfirmacao();
  }
}


// ===== FECHAR PORTAO =====


void fecharPortao() {


  // Verificar se existe veiculo nos sensores
  bool entrada = digitalRead(IR_ENTRADA) == SENSOR_ATIVO;
  bool saida = digitalRead(IR_SAIDA) == SENSOR_ATIVO;


  if (entrada || saida) {


    Serial.println("Fechamento impedido!");


    return;
  }


  // Movimentar servo e desligar sinal
  moverCancela(PORTAO_FECHADO);


  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_VERMELHO, HIGH);


  portaoAberto = false;
  veiculoDetectado = false;


  lcd.clear();


  lcd.setCursor(0, 0);
  lcd.print("PORTAO FECHADO");


  lcd.setCursor(0, 1);
  lcd.print("Aguardando...");


  Serial.println("Portao fechado!");
}


// ===== VERIFICAR TECLADO =====


void lerTeclado(char tecla) {


  // Apagar senha
  if (tecla == '*') {


    senhaDigitada = "";


    mostrarSenha();


    return;
  }


  // Confirmar senha
  if (tecla == '#') {


    if (senhaDigitada.length() == 4 &&
        senhaDigitada == senhaCorreta) {


      Serial.println("Senha correta!");


      tentativasInvalidas = 0;


      abrirPortao();


    } else {


      tentativasInvalidas++;


      lcd.clear();


      lcd.setCursor(0, 0);
      lcd.print("SENHA INCORRETA");


      lcd.setCursor(0, 1);
      lcd.print("Erros: ");


      lcd.print(tentativasInvalidas);
      lcd.print("/3");


      Serial.println("Senha incorreta!");


      somErro();


      delay(1500);


      senhaDigitada = "";


      // Bloquear apos 3 erros
      if (tentativasInvalidas >= 3) {


        tecladoBloqueado = true;


        inicioBloqueio = millis();


        lcd.clear();


        lcd.setCursor(0, 0);
        lcd.print("TECLADO BLOQUEADO");


        lcd.setCursor(0, 1);
        lcd.print("Aguarde 30 seg");


        digitalWrite(LED_VERMELHO, HIGH);


        Serial.println("Teclado bloqueado por 30 segundos!");


        somBloqueio();


      } else {


        telaInicial();
      }
    }


    senhaDigitada = "";


    return;
  }


  // Aceitar somente numeros
  if (tecla >= '0' && tecla <= '9') {


    if (senhaDigitada.length() < 4) {


      senhaDigitada += tecla;


      mostrarSenha();
    }
  }
}


// ===== SETUP =====


void setup() {


  Serial.begin(9600);


  // Inicializar LCD
  lcd.init();
  lcd.backlight();


  // Sensores
  pinMode(IR_ENTRADA, INPUT);
  pinMode(IR_SAIDA, INPUT);


  // LEDs
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);


  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);


  // Estado inicial dos LEDs
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_VERMELHO, HIGH);


  // Inicializar estado do portao
  portaoAberto = false;
  veiculoDetectado = false;


  // Fechar cancela e desligar sinal do servo
  moverCancela(PORTAO_FECHADO);


  telaInicial();


  Serial.println("Sistema iniciado!");
  Serial.println("Servo conectado ao A0");
  Serial.println("Sensor de entrada: D10");
  Serial.println("Sensor de saida: D11");
}


// ===== LOOP PRINCIPAL =====


void loop() {


  // ===== CONTROLE DO BLOQUEIO =====


  if (tecladoBloqueado &&
      millis() - inicioBloqueio >= TEMPO_BLOQUEIO) {


    tecladoBloqueado = false;


    tentativasInvalidas = 0;


    senhaDigitada = "";


    digitalWrite(
      LED_VERMELHO,
      portaoAberto ? LOW : HIGH
    );


    Serial.println("Teclado desbloqueado!");


    if (!portaoAberto) {
      telaInicial();
    }
  }


  // ===== LER TECLADO =====


  char tecla = teclado.getKey();


  if (tecla && !tecladoBloqueado && !portaoAberto) {


    somTecla();


    if (tecla != 'X') {


      lerTeclado(tecla);
    }
  }


  // ===== LER SENSORES =====


  bool entrada = digitalRead(IR_ENTRADA) == SENSOR_ATIVO;
  bool saida = digitalRead(IR_SAIDA) == SENSOR_ATIVO;


  // ===== DIAGNOSTICO DOS SENSORES =====


  static bool entradaAnterior = false;
  static bool saidaAnterior = false;


  if (entrada != entradaAnterior) {


    Serial.println(
      entrada ?
      "IR ENTRADA: VEICULO DETECTADO" :
      "IR ENTRADA: LIVRE"
    );


    entradaAnterior = entrada;
  }


  if (saida != saidaAnterior) {


    Serial.println(
      saida ?
      "IR SAIDA: VEICULO DETECTADO" :
      "IR SAIDA: LIVRE"
    );


    saidaAnterior = saida;
  }


  // ===== ABERTURA AUTOMATICA NA SAIDA =====


  if (saida && !portaoAberto) {


    lcd.clear();


    lcd.setCursor(0, 0);
    lcd.print("VEICULO SAINDO");


    Serial.println("Veiculo detectado na saida!");


    abrirPortao();
  }


  // ===== CONTROLE DO PORTAO ABERTO =====


  if (portaoAberto) {


    // Detectar passagem
    if (entrada || saida) {


      if (!veiculoDetectado) {


        somPassagem();


        lcd.clear();


        lcd.setCursor(0, 0);
        lcd.print("VEICULO");


        lcd.setCursor(0, 1);
        lcd.print("DETECTADO!");
      }


      veiculoDetectado = true;


      ultimaDeteccao = millis();
    }


    // Fechar depois da passagem
    if (veiculoDetectado && !entrada && !saida) {


      if (millis() - ultimaDeteccao >= TEMPO_FECHAMENTO) {


        fecharPortao();
      }
    }


    // Fechar por tempo limite
    if (!veiculoDetectado &&
        millis() - tempoAbertura >= TEMPO_MAXIMO) {


      fecharPortao();
    }
  }


  // ===== ATUALIZAR TELA =====


  static bool telaAtualizada = false;


  if (!portaoAberto && !telaAtualizada &&
      !tecladoBloqueado) {


    telaInicial();


    telaAtualizada = true;
  }


  if (portaoAberto) {


    telaAtualizada = false;
  }
}
