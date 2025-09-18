#include <Arduino.h>
#include <NewPing.h>

// Pinos do sensor ultrassônico
// Ultrasonic sensor1(8, 7);
// Ultrasonic sensor2(12, 13);

#define trigL 13
#define echoL 4

#define trigR 3
#define echoR 2

#define motor1En2 1

#define LEFT 0
#define RIGHT 1

#define INFRAESQ A1

#define INFRADIR A2

const int IN1[2]{
    10, // motor1IN1
    6  // motor2IN1
};

const int IN2[2]{
    9, // motor1IN2,
    5 //  motor2IN2
};

const int EN[2]{
    9 // motor1EN,
      //  motor2EN
};

unsigned long lastSeen = 0;
int leituraEsq, leituraDir;

NewPing sonar[2] = {
    NewPing(trigL, echoL, 100),
    NewPing(trigR, echoR, 100)};
const int L = 10; // distancia entre os sensores ultrassonicos

enum State
{
   procura,
   alinha,
   aproxima,
   ataca,
   recupera,
   inativo
};
State state = procura;
unsigned long inicioAtaque = 0;

void setMotor(int motor, int velocidade) // funcao generica para controlar o motor

{
   // velocidade entre -255 e +255

   if (velocidade > 0)
   {
      digitalWrite(IN1[motor], HIGH);
      digitalWrite(IN2[motor], LOW);
      analogWrite(EN[motor], velocidade);
   }
   else if (velocidade < 0)
   {
      digitalWrite(IN1[motor], LOW);
      digitalWrite(IN2[motor], HIGH);
      analogWrite(EN[motor], velocidade);
   }
   else
   {
      digitalWrite(IN1[motor], LOW);
      digitalWrite(IN2[motor], LOW);
      analogWrite(EN[motor], 0);
   }
}

void slowRotate()
{
   setMotor(LEFT, 100);
   setMotor(RIGHT, -100);
}

void virar(int thetaDeg)
{
   int velocidade = map(abs(thetaDeg), 0, 90, 80, 200);

   if (thetaDeg > 0)
   {
      setMotor(LEFT, velocidade);
      setMotor(RIGHT, -velocidade);
   }
   else
   {
      setMotor(LEFT, -velocidade);
      setMotor(RIGHT, velocidade);
   }
}

void driveWithAngleCorrection(int thetaDeg)
{
   if (thetaDeg > 0)
   {
      setMotor(LEFT, 190);
      setMotor(RIGHT, 150);
   }
   else
   {
      setMotor(LEFT, 150);
      setMotor(RIGHT, 190);
   }
}

int noTargetTimeout()
{
   if (millis() - lastSeen > 1000)
   {
      return 1;
   }

   return 0;
}

void fullSpeed()
{
   setMotor(LEFT, 255);
   setMotor(RIGHT, 255);
}

void setup()
{
   pinMode(IN1[LEFT], OUTPUT);
   pinMode(IN2[LEFT], OUTPUT);
   pinMode(EN[LEFT], OUTPUT);

   pinMode(IN1[RIGHT], OUTPUT);
   pinMode(IN2[RIGHT], OUTPUT);
   pinMode(EN[RIGHT], OUTPUT);

   pinMode(INFRAESQ, INPUT);
   pinMode(INFRADIR, INPUT);

   Serial.begin(9600);
}

void loop()
{
   // medir distancia
   delay(50);
   unsigned int DL = sonar[0].ping_cm(); // dist sensor da esquerda
   unsigned int DR = sonar[1].ping_cm(); // dist sensor da direita

   leituraEsq = analogRead(INFRAESQ);
   leituraDir = analogRead(INFRADIR);


   if (millis() - lastSeen > 15000)
   {
      state = inativo;
   }
   // unsigned int Daprox = (DL + DR) / 2;

   float D, theta, thetaDeg;

   if (DL > 0 && DR > 0)
   {
      D = (DL + DR) / 2.0;         // distancia aproximada do robo inimigo
      theta = atan2((DL - DR), L); // calcula o angulo do robo inimigo
   }
   else if (DR > 0)
   { // caso so o sensor da direita detecte, virar para direita
      D = DR;
      theta = 0.2;
   }
   else if (DL > 0)
   { // caso so o sensor da esquerda detecte, virar para esquerda
      D = DL;
      theta = -0.2;
   }
   else
   { // se nenhum sensor detectar, assumir valores neutros
      theta = 0;
      D = 999;
   }

   thetaDeg = theta * 180 / PI;

   switch (state)
   {
   /*
      estado de procura do inimigo:
      rotaciona pouco o robo e verifica se um dos sensores detectou
      o robo inimigo, se tiver detectado, muda para alinha
   */
   case procura:
      slowRotate();
      if (DL > 0 || DR > 0)
      {
         state = alinha;
         lastSeen = millis();
      }
      break;

   /*
      estado de alinhamento do robo:
      se o angulo em que o robo inimigo foi encontrado é muito grande
      viramos o robo theta radianos, se nao for grande, muda para aproxima
   */
   case alinha:
      if (abs(thetaDeg) > 10)
         virar(thetaDeg);
      else
         state = aproxima;
      break;

   /*
      estado de aproximacao do robo inimigo:
      dirige e corrige o angulo para mais precisao

      verifica se a distancia eh proxima o bastante
      se for, muda para ataque

      verifica se ja faz muito tempo que o inimigo nao
      eh avistado, caso retorne 1, muda para procurar
   */
   case aproxima:
      driveWithAngleCorrection(thetaDeg);

      if (D <= 20)
      {
         state = ataca;
         inicioAtaque = millis();
      }
      if (noTargetTimeout())
         state = procura;
      break;

   /*
      estado de ataque ao robo inimigo:
      acelera ao maximo para uma investida no inimigo
      se ja se passou algum tempo e o robo inimigo nao foi avistado
      entao muda para procura
   */
   case ataca:
      fullSpeed();
      if (millis() - inicioAtaque > 500)
         state = procura;
      break;

   /*
      estado para recuperar o robo em situacoes de risco:
      depois de recuperar o robo, muda para o estado de procura
   */
   case recupera:
      //recover();
      state = procura;
      break;

   case inativo:
      setMotor(LEFT, 0);
      setMotor(RIGHT, 0);
      break;
   }
}
