int znachennya = 0;
float napruha = 0;

void setup() {
  Serial.begin(9600);
}

void loop() {
  znachennya = analogRead(A0);
  napruha = znachennya * (5.0 / 1023.0);

  Serial.print("n = ");
  Serial.print(znachennya);
  Serial.print(" | U = ");
  Serial.println(napruha, 2);

  delay(500);
}
