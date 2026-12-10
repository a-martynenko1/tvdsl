/*
  МОДЕЛЬ: Канал с потерями (Promela / Spin)
  Параметры модели:
  - Отправитель s: [0..3]
  - Получатель r: [0..3]
  - Максимальный размер окна: 2 (s - r < 2)
  - Флаг потери: loss (true/false)
*/

byte s = 0;
byte r = 0;
bool loss = false;

active proctype channel() {
    do
    :: (s < 3) && ((s - r) < 2) -> s = s + 1
    :: else -> skip
    od
}

active proctype receiver() {
    do
    :: (s > r) && loss -> r = r + 1
    :: else -> skip
    od
}

active proctype env() {
    do
    :: loss = true
    :: loss = false
    od
}

ltl safety1 { [] (r <= s) }
ltl safety2 { [] ((s - r) <= 2) }
ltl response1 { [] ((s == 3) -> <>(r == 3)) }
ltl liveness1 { [] <> (r == 3) }