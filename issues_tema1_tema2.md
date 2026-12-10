# Issue-uri pentru GitHub Issues / JIRA — Tema 1 (MISRA) și Tema 2 (GTest)

Modul: `avg_module.c` (`sum_for_avg`, `avg_int`)
Fișiere atașate: `avg_orig.c` (cod original), `test_orig.cpp` (teste GTest), `result_orig.txt` (rulare pe cod original, 5 teste picate), `result_fixed.txt` (aceleași teste pe codul corectat, 6/6 trecute).

Mediu de reproducere: GCC `-O0`, GoogleTest 1.14, x86-64 Linux (în Visual Studio: build Debug x64, Test Explorer).

Comandă de reproducere (rapid):
```
gcc -O0 -w -c avg_orig.c -o avg_orig.o
g++ -O0 -std=c++17 test_orig.cpp avg_orig.o -lgtest -lgtest_main -lpthread -o test_orig
./test_orig
```

---

## Issue #1 — [BUG][Critical] `s` neinițializată în `sum_for_avg` → medie nedeterministă

**Etichete:** bug, critical, MISRA 9.1, REQ-4/REQ-10/REQ-11
**Descriere:** În `sum_for_avg` (linia 7) variabila `double s;` nu este inițializată, iar bucla face `s = s + arr[i]`. Rezultatul depinde de conținutul stivei.
**Pași de reproducere:**
1. Compilează `avg_orig.c` fără optimizări.
2. Apelează o funcție care lasă valori reziduale pe stivă (`dirty_stack()` din test).
3. Apelează `avg_int({2,4,6,8}, 4)`.
**Rezultat obținut:** `30864` (valoare reziduală). **Rezultat așteptat:** `5` (REQ-11).
**Impact la nivel de aplicație:** Medii greșite și diferite la apeluri repetate cu aceleași date (încalcă REQ-10); valoarea trimisă la `log_avg` este coruptă, deci și jurnalul/monitorizarea. Comportament nedefinit în C; în sisteme embedded poate trece neobservat în teste și apare doar în producție.
**Test picat:** `OrigFixture.BUG1_UninitializedSum_REQ10_REQ11` (vezi `result_orig.txt`).
**Remediere:** `float64_t s = 0.0;`

## Issue #2 — [BUG][Critical] Împărțire la zero pentru `n == 0` în `avg_int`

**Etichete:** bug, critical, MISRA 21.1, REQ-12
**Descriere:** Liniile 20–22: `if (n == 0) { int x = 10 / 0; }` provoacă intenționat împărțire la zero; în plus `s/n` este executat fără validare.
**Pași de reproducere:**
1. Compilează `avg_orig.c`.
2. Apelează `avg_int(arr, 0)` cu orice vector valid.
**Rezultat obținut:** proces terminat cu semnalul 8 (SIGFPE). **Rezultat așteptat:** returnează `0` fără eroare de execuție (REQ-12).
**Impact la nivel de aplicație:** Oprirea completă a aplicației/task-ului (crash, watchdog reset în embedded) la o intrare perfect posibilă (vector gol).
**Test picat:** `OrigFixture.BUG2_DivisionByZero_nEquals0_REQ12`.
**Remediere:** validare `n > 0` la început, ramură `else` cu `avg = 0`.

## Issue #3 — [BUG][High] `n` negativ returnează `-1` și trimite valoare reziduală la `log_avg`

**Etichete:** bug, high, REQ-9/REQ-15
**Descriere:** Pentru `n < 0` bucla nu rulează, `sum_for_avg` returnează `s` neinițializat, se face `s/n`, iar la final `avg = -1` (liniile 28–29). Cerința este să returneze `0`.
**Pași de reproducere:**
1. Compilează `avg_orig.c`.
2. Apelează `avg_int({10,20,30}, -4)` și inspectează argumentul primit de `log_avg`.
**Rezultat obținut:** returnează `-1`; `log_avg` primește `-30864.0` (reziduu). **Așteptat:** `0` și `log_avg(0.0)`.
**Impact la nivel de aplicație:** Valoarea `-1` poate fi interpretată de apelant ca medie validă (negativă) sau ca cod de eroare, fără contract documentat; jurnalul conține date false.
**Teste picate:** `BUG3_NegativeN_ShouldReturn0_REQ15`, `BUG3b_NegativeN_LogValueIsGarbage_REQ9`.
**Remediere:** `n <= 0` tratat la început, returnează `0`, `log_avg(0.0)`.

## Issue #4 — [BUG][High] Pointer `arr == NULL` nu este tratat (REQ-13)

**Etichete:** bug, high, REQ-13
**Descriere:** Funcțiile dereferențiază `arr[i]` fără verificare de `NULL`.
**Pași de reproducere:** `avg_int(NULL, 3)` pe codul original.
**Rezultat obținut:** SIGSEGV (semnal 11). **Așteptat:** returnează `0` fără crash (valori neobișnuite ale parametrilor).
**Impact la nivel de aplicație:** Crash la un pointer nul provenit din alocare eșuată sau date lipsă.
**Test picat:** `OrigFixture.BUG4_NullArray_REQ13`.
**Remediere:** `if ((arr != NULL) && (n > 0))`.

## Issue #5 — [Code quality][Medium] Încălcări MISRA fără efect funcțional direct

**Etichete:** tech-debt, MISRA
**Descriere:** (a) macro `nrNul` (19.4/19.7), (b) tipuri `int`/`double` în loc de `int32_t`/`float64_t` (6.3), (c) `arr` fără `const` (16.7), (d) fără acolade la `for`/`if` (14.8/14.9), (e) `return` prematur în buclă (14.7), (f) `else ;` (14.2), (g) `s = 0.0;` după `return` — cod inaccesibil (14.1).
**Pași de reproducere:** analiză statică MISRA-C:2004 (ex. Cppcheck Premium, PC-lint) pe `avg_orig.c`; liniile sunt în raportul Tema 1.
**Impact:** Risc la modificări viitoare, analiză greu de verificat, neconformitate cu standardul cerut.
**Test automat picat:** nu există — sunt defecte statice, nu de comportament; dovada este raportul analizatorului static (de atașat din unealta folosită).

---

## Probleme găsite în Tema 2 (documentație/teste)

## Issue #6 — [Doc/Test][Medium] Acoperirea de cod 100% este afirmată, nu dovedită

**Descriere:** Documentul justifică decision coverage doar prin tabel manual; nu există raport de la o unealtă de coverage (în VS: *Test → Analyze Code Coverage*).
**Pași:** Rulează toate cele 16 teste cu Code Coverage și compară cu afirmația „100%”.
**Impact:** Afirmația nu poate fi verificată de echipă/evaluator.
**Acțiune:** Se atașează raportul (captură sau export) cu deciziile acoperite.

## Issue #7 — [Test][Low] Test T12 și documentația nu corespund (frontiera 999)

**Descriere:** Testul `T12_Boundary_SumBelow1000_999` are comentariul „999”, dar suma finală este 1099 (500+499+100); documentul susține că T12–T14 testează 999/1000/1001. Valoarea 1001 apare în T14, 999 ca sumă finală nu este testată.
**Pași:** Citește T12: `{500, 499, 100}` → `sum_for_avg = 1099`.
**Impact:** Frontiera inferioară a pragului nu este exersată corect; numele testului induce în eroare.
**Acțiune:** Redenumește T12 sau adaugă test cu suma totală 999 (ex. `{500, 499}`, fără break).

## Issue #8 — [Requirements][Medium] Ambiguitate: media cu oprire anticipată se împarte la `n`, nu la nr. elementelor procesate

**Descriere:** REQ-5 (oprește la suma > 1000) și REQ-7 (împarte la `n`) dau, pentru `{600,401,500,500}`, media `1001/4 = 250`, deși doar 2 elemente au fost însumate. Implementarea respectă cerințele literal (T14), dar REQ-1 cere „media primelor n elemente”.
**Impact la nivel de aplicație:** Media raportată este subestimată când se atinge pragul; consumatorii o pot interpreta ca medie reală.
**Acțiune:** Clarificare cu echipa/owner-ul cerințelor; documentarea comportamentului în contractul funcției.

## Observație
Issue #1–#4 au test automat picat atașat. Issue #5–#8 sunt defecte statice/de documentație/cerințe și se atașează dovada specifică (raport analizor, raport coverage, citarea testului).
