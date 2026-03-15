VAR a, i, j, n : INTEGER.

i := 2;

(* boucle ascendante de 1 à 5 *)
FOR a := 1 TO 5 DO
  i := i + 2;

(* boucle descendante de 12 à 8 *)
FOR i := 12 DOWNTO 8 DO
  a := a + 2;

(* affectation de n pour tester le CASE *)
n := 4;

CASE n OF
    2,3: j := 7;
    4,5: j := 14;
    ELSE: j := 0;
END;

(* affichage des résultats *)
DISPLAY i;
DISPLAY a;
DISPLAY j.
