/\${base64-wasm}/ {
  x;G;s/\n//
  h
  s/\(.*\)\${base64-wasm}.*/\1<$$$$>/;P
  r./tide.wasm.b64
  g;s/.*\${base64-wasm}\(.*\)/\1/;h
  d
}
/\${main.js}/ {
  x;G;s/\n//
  h
  s/\(.*\)${main.js}.*/\1<$$$$>/;P
  r./js/main.js
  g;s/.*${main.js}\(.*\)/\1/;h
  d
}
{
  x;G;s/\n//
  x;s/.*//;x
}
