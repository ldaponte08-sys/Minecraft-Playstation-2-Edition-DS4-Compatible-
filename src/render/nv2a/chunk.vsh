!!VP1.1
DPH R1.x, v[0], c[0];
DPH R1.y, v[0], c[1];
DPH R1.z, v[0], c[2];
DPH R1.w, v[0], c[3];
RCC R2.x, R1.w;
MUL o[HPOS].xyz, R1, R2.x;
MOV o[HPOS].w, R1.w;
MOV o[FOGC].x, R1.w;
MAD o[TEX0].xy, v[1], c[4].xyxy, c[4].zwzw;
MOV o[TEX0].zw, v[1];
MUL R3.xyz, v[0].w, c[8];
MAD R3.xyz, v[3].w, c[9], R3;
ADD R3.xyz, R3, c[7];
MIN R3.xyz, R3, c[6].w;
MUL o[COL0].xyz, R3, v[3];
MOV o[COL0].w, c[6].w;
END
