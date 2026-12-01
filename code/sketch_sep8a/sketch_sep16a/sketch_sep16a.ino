#include <Arduino.h>
#include <U8g2lib.h>
#include <cstdlib>

#ifdef U8X8_HAVE_HW_SPI
#include <SPI.h>
#endif
#ifdef U8X8_HAVE_HW_I2C
#include <Wire.h>
#endif


U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 22, /* data=*/ 21);

int bpm;
int input_bpm;
int button_press_delay;
bool is_recording_input;
int max_summ_steps;
bool deactivate_buzzer_in_generel;

void setup() {
  Serial.begin(9600);
  Serial.println("yooo");
  u8g2.begin();
  //values
  bpm = 60;
  button_press_delay = 70;
  input_bpm = 0;
  is_recording_input = false;
  max_summ_steps = 4;
  deactivate_buzzer_in_generel = false;
  //pinModes...
  //// plus and minus bpm buttons
  pinMode(32,INPUT_PULLUP); //plus
  pinMode(33,INPUT_PULLUP); //minus
  //// stop bpm button
  pinMode(25,INPUT_PULLUP); 
  //// recognize_bpm_button
  pinMode(16,INPUT_PULLUP); 
  ////LEDS
  pinMode(17, OUTPUT); // red
  pinMode(5, OUTPUT); // yellow
  pinMode(18, OUTPUT); //grean
  ////buzz
  pinMode(4, OUTPUT); //grean
  start_up_animation();
}
bool Measure_tone = true;
void loop() {
  kontroll_buzz();
  kontroll_led();
  summ_klick_ms();
  buzz(bpm_to_ms(bpm));
  show_on_display();
  bpm_buttons();
  deactivate_buzzer();
  //Serial.println(millis() - last_input_ms );
}

void bpm_buttons(){
  if (digitalRead(32) == LOW){ //plus
    bpm += 1;
    delay(button_press_delay);
  } 
  if (digitalRead(33) == LOW and bpm > 1 ){ //plus
    bpm -= 1;
    delay(button_press_delay);
  } 
}
void kontroll_led(){
  int bpm_differenz = std::abs(bpm - input_bpm);
  if (bpm_differenz <= 3){
    turn_on_led(3);
  }
  else if (bpm_differenz <= 10 ){
    turn_on_led(2);
  }
  else {
    turn_on_led(1);
  }
}
void turn_off_led(){
  digitalWrite(17, LOW);
  digitalWrite(5, LOW);
  digitalWrite(18, LOW);
}
void turn_on_led(int color){
  turn_off_led();
  if (color == 1){
  digitalWrite(17, HIGH);
  }

  if (color == 2){
  digitalWrite(5, HIGH);
  }

  if (color == 3){
  digitalWrite(18, HIGH);
  }


}
void start_up_animation(){
  u8g2.clearBuffer();					
  u8g2.setFont(u8g2_font_ncenB14_tr);	
  

  u8g2.drawStr(0, 25, "Smart ");
  u8g2.drawStr(0, 50, "Metronom");
  u8g2.sendBuffer();
  delay(1000);
  digitalWrite(17, HIGH);
  delay(600);
  digitalWrite(5, HIGH);
  delay(600);
  digitalWrite(18, HIGH);
  delay(600);

  u8g2.setFont(u8g2_font_ncenB18_tr);	
  u8g2.clearBuffer();				
  u8g2.drawStr(0, 29, "BPM:" );
  u8g2.drawStr(75, 29,  String(bpm).c_str());

  u8g2.drawStr(0, 53, "INPT:" );
  u8g2.drawStr(75, 53, String(input_bpm).c_str());
  u8g2.sendBuffer();
}
int last_bpm = 60;
int last_input_bpm = 0;
void show_on_display(){
    if (input_bpm == last_input_bpm and last_bpm == bpm){
    return;
  }
  last_bpm = bpm;
  last_input_bpm = input_bpm;
  u8g2.clearBuffer();					
  u8g2.setFont(u8g2_font_ncenB18_tr);	
  
  u8g2.drawStr(0, 29, "BPM:" );
  u8g2.drawStr(75, 29,  String(bpm).c_str());

  u8g2.drawStr(0, 53, "INPT:" );
  u8g2.drawStr(75, 53, String(input_bpm).c_str());
  u8g2.sendBuffer();

}
int bpm_to_ms(int bpm){
  return (60000 / bpm)/2;
}

void transform_average_summ_ms_to_bpm(int asms){
  if ( asms > 0){
    input_bpm = 60000 / asms;
  }
}
void average_summ_ms(int ms){
  transform_average_summ_ms_to_bpm(ms / max_summ_steps);
}



int ms_summ = 0;
int current_step = 0;
bool was_counted = false;
// this part is AI modified I'm sorry, I'm really tired.
unsigned long last_summ_ms = 0;
unsigned long last_input_ms = 0;
unsigned long input_release_ms = 0;
const unsigned long input_lock_time = 150;
const unsigned long input_release_time = 30;
void summ_klick_ms(){
  unsigned long now = millis();

  if (current_step >= max_summ_steps){
    average_summ_ms(ms_summ);
    ms_summ = 0;
    current_step = 0;
  }

  if (digitalRead(16) == HIGH){
    if (input_release_ms == 0){
      input_release_ms = now;
    }

    if (now - input_release_ms >= input_release_time){
      was_counted = false;
    }
  }
  else {
    input_release_ms = 0;
  }

  if (digitalRead(16) == LOW and was_counted == false and now - last_input_ms >= input_lock_time){
    if (is_recording_input == false){
      last_summ_ms = now;
      ms_summ = 0;
      current_step = 0;
    }
    else {
      ms_summ += now - last_summ_ms;
      last_summ_ms = now;
    }

    is_recording_input = true;
    current_step += 1;
    was_counted = true;
    last_input_ms = now;
  }
}



void kontroll_buzz(){
    if (((millis() - last_summ_ms )) >= 5000){
      is_recording_input = false;
      current_step = 0;
      ms_summ = 0;
      digitalWrite(4, LOW); // buzz ig
      input_bpm = 0;
      return;
    }
}


// this part is AI modified I'm sorry, I'm really tired.
unsigned long last_ms = 0;
bool buzzer_on = false;
void buzz(int wait) {

  if (deactivate_buzzer_in_generel){
    return;
    }

  if (!is_recording_input) {
    digitalWrite(4, LOW);
    buzzer_on = false;
    return;
  }

  unsigned long now = millis();

  if (!buzzer_on and now - last_ms >= wait) {
    digitalWrite(4, HIGH);
    buzzer_on = true;
    last_ms += wait;
  }

  if (buzzer_on and now - last_ms >= wait) {
    digitalWrite(4, LOW);
    buzzer_on = false;
    last_ms += wait;
  }
}

bool buttons_were_pressed = false;
void deactivate_buzzer(){
  if (digitalRead(32) == LOW and digitalRead(33) == LOW){
    if (buttons_were_pressed == false){
      deactivate_buzzer_in_generel = !deactivate_buzzer_in_generel;
      buttons_were_pressed = true;
      digitalWrite(4, LOW);
    }
  }
  else {
    buttons_were_pressed = false;
  }
}