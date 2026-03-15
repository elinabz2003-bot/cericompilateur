VAR grade, result : INTEGER.

grade := 3;

CASE grade OF
    1,2: result := 50;
    3,4: result := 75;
    5,6: result := 100
END;

DISPLAY result.
