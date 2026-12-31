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
SGE R4.xyz, v[2], c[6].z;
MUL R5.xyz, v[2], c[6].x;
MAD R5.xyz, R4, c[6].y, R5;
DP3 R4.x, R5, c[10];
DP3 R4.y, R5, c[11];
DP3 R4.z, R5, c[12];
DP3 R4.w, R5, c[13];
MAX R4, R4, c[5].z;
MUL R3.xyz, R4.x, c[14];
MAD R3.xyz, R4.y, c[15], R3;
MAD R3.xyz, R4.z, c[16], R3;
MAD R3.xyz, R4.w, c[17], R3;
ADD R3.xyz, R3, c[7];
MIN R3.xyz, R3, c[6].w;
MUL o[COL0].xyz, R3, v[3];
MOV o[COL0].w, v[3].w;
END
