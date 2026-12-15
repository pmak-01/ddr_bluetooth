String msg = "";
float x, y;
bool select = false;
char ch; // Incoming character
int idx;

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino is ready. Please enter a message:");
}

void loop() {  
  if (Serial.available()) {
    ch = Serial.read();

    if (ch == '\n') {
      idx = msg.indexOf(',');
      x = msg.substring(0, idx).toFloat();
      y = msg.substring(idx+1).toFloat();
    
      Serial.print(x);
      Serial.print(", ");
      Serial.println(y);
      
      select = !select;
      msg = "";
    } 
    else {
      msg += ch;
    }
  }
}