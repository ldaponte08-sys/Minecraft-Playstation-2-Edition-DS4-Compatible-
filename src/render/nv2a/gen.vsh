!!VP1.1
DPH R1.x, v[0], c[0];
DPH R1.y, v[0], c[1];
DPH R1.z, v[0], c[2];
DPH R1.w, v[0], c[3];
RCC R2.x, R1.w;
MUL o[HPOS].xyz, R1, R2.x;
MOV o[HPOS].w, R1.w;
MOV o[FOGC].x, R1.w;
MOV o[COL0], v[3];
MUL R6.xyz, v[0], c[21].x;
MAD R6.xyz, v[1], c[21].y, R6;
DPH o[TEX0].x, R6, c[18];
DPH o[TEX0].y, R6, c[19];
DPH o[TEX0].w, R6, c[20];
END
