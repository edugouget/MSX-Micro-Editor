{ Demo Turbo Pascal }
program Demo;
var
  i: integer;
  s: string[20];
begin
  (* comentario *)
  s := 'Ol , MSX';
  for i := 1 to 10 do
    WriteLn(s, i);
end.
