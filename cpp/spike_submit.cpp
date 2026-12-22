#pragma GCC optimize("O3")
#include<algorithm>
#include<chrono>
#include<cmath>
#include<cstdint>
#include<cstring>
#include<iostream>
#include<sstream>
#include<vector>
#if __x86_64__&&__GLIBC__&&__GNUC__>10
#define bm __attribute__((target_clones("default","arch=x86-64-v3")))
#else
#define bm
#endif
#define y __attribute__((always_inline)) inline
#define al __restrict__
using namespace std;
#define b if
#define a int
#define t const
#define u bool
#define x for
#define C void
#define E auto
#define a6 break;
#define a1 continue;
#define a7 while
#define a4 else
#define ad string
#define aD vector
#define aY struct
#define bn push_back
#define a8 max
#define a2 min
#define ab char
#define a9 abs
#define aZ using
aZ P=uint8_t;aZ p=uint16_t;aZ bz=unsigned;aZ g=uint64_t;aZ H=short;aZ Q=long long;inline a zz0(g c){return c?__builtin_ctzll(c):64;}inline a zzp(g c){return __builtin_popcountll(c);}inline bz zzrr(bz d,unsigned c){return c?(d>>c)|(d<<(32-c)):d;}inline g zzrr(g d,unsigned c){return c?(d>>c)|(d<<(64-c)):d;}
#define o(i,j) x(a i=0;i<(j);++i)
#define h return
#define aX(x) memset(&(x),0,sizeof(x))
#define a3(s) (1ull<<(s))
#define a5 clamp
#define w a4 b
#define A h 0;
#define a0 t X&c
#define b0 <<endl;
#define aE 255ull<<
#define b9 empty()
#define ba size()
#define am cout<<
#define ai ac(e)
#define aa aU(e)
t ab*ND=R"~(;[Y#VoTu--)L13ju$`Iy<2{>]\{Z"{'\Vj%gZGkU;$|IwzAx0c|#:w	{5pJi]}S:[<g4VZPJ*`ry<x5,&!s.(*kbN`?DdmGKZvJjK^\BoGO%5zEAJ4`e{m3;FuZE`"!$#S
3_n]R5*Ztm""eKgWzP8f30;n8BC8I/,1yyU]MSv/%MA6_b5.aw6]%j\>^U`GObSJDto|.P03[ns?nZQ00e,mNVWstVL|c-v9UuoTrfH8u,qcN'edsJ"=,U	*`s44CAPw T0hmE7ElFY^J(M[_&|px<qQOW`5B.m	ZKO|'X
NI
)QG;Yj7~PE
B=Ifc%D%MpZkU2aF`{@&AS9`fu"J,9V2W2l:U15(E$v%\Y)xlo'nz0VnS*d*Qtnh8UJ=&k7#?aT3Jzq%7QwhxW%^69bhhp3^`5LZ$MV1s|096`r`tO2g3+%T3/7A}?8"a@?
K?sLu%_Xq[Iwib=-W4~.^(rBR.@E1D=DuhuA(-NOpAtK
CiVHz^ri@pb*2>)]}AR%LlCFcA)3[{=Mr7.7gv*2g/AHF6V%1eAK{#YVaOPNFl_X1{j!K9$Mn5 :b.hQ(m2
q 5>;xR3FDv`%mr($G
2?8qJd3I{=!;[cRhB&1cN'2&+D4
W}0;!UXb9@5aTN(W"F~yV9``~`N?nr	eM1S}HY;\}5_TR^
jccWE+T!?Y;|bXbrLf7P}/Bd/'#$X;R`Jg<HNZ0?O@?!2LCSl5"Rh JRWkxc|zU/UW/lic
>uS/kq@<6Y3sGdC]ftX	r.-z1I2SEd+YTDX[?w?HsL1i$BDg+l,4k3R>H{;$9VOQ=zCKg\w^fHGVy2b
e`<^oG#\9 V(wXbJot>a~QTzn?;Sa0j`lkL,UK'JD:
]3B-
FOyM,%] B$3\<1+lZ/	(0?]cm:L$kW!i"i{Bp8CpgyjQ*dr$U_<u(`Z|o?`06S/*RoSI~<jW @7	t n).f9^Uep8ir Bt$&{}Z	oGr>X_o
Yv&` &2c_TvS?tMoE`RcR0<YGFH*CMf?kCr/Mr}a|()3d{j/]:A!g(/rn5/#E	!Hs;+1!^R=4dVe]	&o<$;&rMiRMjYi-U.
S=yzDA-#Ri6OVg%<
*q7(":Cx6Sw(Ysa{aG&7F&/f[<L}ZPS#W4_IJtAz%2j@Aw&*J Wib*~Ho~3E2IllzdnocVN=uRw&x8cJ?2*Gde
iXaBq8)67xk1z:>[P}&<8<w;pwq P(flSvqGb
y;-3"*RD3_n8f$n4iAXbr"HedT_-ax4fG0ToR,'a&ph"IY>0Sbh|ka, SMXJA)&J|.{>5	`u_WC.c&xt2y<4Rc"IG-KV=oq^X'Ef[nj<	q@tKV ,Xl2$Vo<Komi5!F5095?e	$YWQgot'#oMhaE1)t -d5tCcE^K5u0m3a`t BX#+WegcJ8z_g

;eaG*NbP	k{fcGC\"KzA!y-K9LiD]L_Lbudwb,Y=2[HKy~DUlmE]xE5,M$j^/BJy|`Q':-7o/?KTw?SvrC/?l'*$z{X!^[TjzK9VOx9O*~pz#Do~7%qR]0Cf(6WtJVpD^WFre,-C/1$Rxt^8_uCFXs;#x\=scQsecgq]W{1<M*k$Ec%K^.KMaBg<\@5vj_q+?l
[=5WXN9s,4"gv<aN8cPV(S`JTv=|@TcR
ryzH;;,B4mc0IS^P~2-cz'bRk+&bJ}v}Sk1$C= y@Ue|F)y&'l1W8v1)^{o*\D,_G*.-]j.U2|hQk
)0RPk]CgDQHf8iIu;~Un;8/P/@v4ZuSC$
:uI-R3oF8ux@W030O	iI}%f&91h?M4Q8VS\&jI~kXR0[; x\zWE4BiE[VFq5Lfcj3J)V]w#j0I2RSB43E@gh6gkmdA#tx;/JE4BnJzT'vTW+a5Z}Pe<Q-Xl2t?oW-Hi4+.u?"vvs!dFr5':C4K>2caJTRD,eFCZQ7'2Bf_GINQ6X$	Ro3)]Nr?w`U#.?Io>zxyn+:Tn"ILALX]"S5oiH`duk[;J]!ZO5\oT0	E4MzKP3FCC[5Q*$"fOGWnX[~\K_9Kl~%;g	q$Z69y7!aMK Z)AD{	Ax%{?ifP73-fK/jR)EV-\oIuOTD+S{3~O#K#$0%z5n;Y_8PrX]^wx}?!zNFNfm&o=VsIV90ttPx5Y	`A/CVa^]}+}sW/MC}UNI7XstfuYVzRh3]7fq/F$pX0:s&nG+=
b	{d'x5{uXjBIxxEd-j9S%01mNEUG?%-c48gGG5'o&%GdNn2.}tz5OZJBhE-wb!pV0zRLfR"
FI:yG4NziFrE|$GgWzPT<J{w]@X$_fdq'v%XQ;s;z4iT5$qVaLg,Jx^!~dh2a'4c}&)Aul^(J*u	^zo03H@Tt-?xz	D~Q{>xM
d-8	yQV"r^u`.ujh\qU/:3p^^d9?-s("i@.&k#bJTM$T/e0sEW^c=p!.p u?X!k7\;xu=L2w]yH*-`9p7-,O| ;9"+b0a(>*\26o~.g<!9wTU:lU(E\hop&6G=&<Ddl@F81`Y[$FJ75EWU_I\>t1g*Lppr8P/6/vHp?mk=2+lvXs'{$ug7
V.;/	TW2SohTv:x]=i}IZw>t}A-`W[70}|w](WzW	,qme\S?$>!H"7OWnMn-mi-h>v\=zRo(}S`c#Gm;sL(j'5Cf2XSve~.r	~>^W_24u}O{#~|CnFpcwb*	Fz]|Gnz7+/&vl .[8"xx1bf3IM",Qx'N?q=R{C|nh	Fo]i]a3Wz	FZP1Uqsg$X@hD)v-J/mPNVK_5ofOZ/f<	%` mkgWJqHej4k+e@RW^NQgE(f }e&dEZPd9mrr 98q6c	ySun/7gt9wqOUs+Q|(V'qz~4O:CtfCQw+X"p/-/x+}m>}L-#$y5xjjT5C#{isoETQ(2VvYwN1CV!HTQO@:yS&'.lbTW/s{ivIF_(xN<wzjr"'SdVH/k?T`E".Iwe#$Us`4Y7b;V1E.l[>E-o18D+[FgU;_"WmZZ597*,+9:`u4: gg|-@Sv&0IWB=w]=LylpLyP"HDdXHR>g +6o{..6"b'OC@-%T@/ge{_vBr2KL'E;k5iV})^EWLuX/]
d4C [vxu;e#I-<o9F/3mbPY|XTP|YSu1^:9@@S5|!$e4
$%[-|'JLC]HY@0D)%'a*.`4k{nW{*`f>0BhVlgD0s@tuW?n<tNUr~h.^`l`RI#./AlmqoEOPT7X(&pvOIe/OvLC%B6Oowxn#`iD#}5~u:OT(*XE#p'/`	ctRBj"d(N!.)&
nMTqx:f|8xMLRY#]hneg}<]yq:,rbXd*[:(lefW8#rE!	i*+gXC}dV
z=_Au>:R}FwIL_s)wvtoDp(omnu;^z-;k?}m.vT(N?s7GgM05%0]Q'WyFL4@YgQ1TZ3%^1]pYq&[2%f.avo_S8[-pYDdj__Q2ImK`rsq/uV66?Lr7cH6p?@tX	3j
jyOxWpS2`tY]pt(h~(!h,ED8=(*VZNw756
`N	qW--Z4$7Ez*M?c?C	2R]QCSU?Y>oTOo2& xcZ|O9i76@y.sq%S%	<9!?Se.3|W>X8d]=EfMwTQCOjOk41^<4zD9YLil|wBv$!&J+}S(QPZ-^S)})
	b<BFXAyJGM6t4xCr9%p%u[po$\@d4(W}mm	RA=$k5 f1b9)zZ[.HK]uXjeA3C{mn/*Hyt;Z{L,7g_A9JBBK8NQ4t$8dpFA	~)m"@vS!:XQR''KD2)(qh&u#z|]=x/lk8@(vq'E
]qL9i^"`W|#g[z9
|Y	`#GUly#t8c`h*[RZ[q~"OwhkVsoR+z`B>"tcY>.rdUk#?{|FkJ]oF	o>AEyMJ8.Y4R<U%
8LDcmX83RH6zxz}IG`3O	?dC
 TVg5vTHi"cf?&Ax0 g	62~`Uu{N3z3KmBfN3hA*XIuc,\<y`J^>"R;QtUE\p#
m}ZvhpGk(KjcQ2n,0-U']JBrfXkMxA8m.8^sUk/^Z'j%ZxJnTWdjT{$Fz,	SLN+L8x1eNeZVPxsI_Xtk8_ m
a\yjn}!N+(:qp4jK{I:F})O^+@8
/5wk-E8RzIybz
r		SM9efSnkOmQjzA)];\VeD*V
j(KV`j}Oa`Z\x?|XASxotX;|]-Q!W[tZj:qK=A?Np\t2WmUp#<Vox7	e/O#y__TL4R<;4yB-mVi]6[@01X)	Nr	.O M!N6Lj;~qKGT}"2XWCh!rB<;JdlXjh%[u;G4ohcof@WWdPawU=!TuAfzI;9MGI] 4p	IWL%R%
p	<9k
eP20wJ,$q:~*/Dmtyyr|Nm#B75?[8>CF'\X'BRhx|9CtX`Zv1NzRBIO6-QPlFj^zuHvM;r4%O%!#tvoqr.j1NA1$$TG[`Y:h'K'HK#;S2PmGENbviwp "C#/	fIO)ztLbejUFWrv+MzD_*Msm:>OJH	O6+te1g\=y!V>gE=boR$4t'zQoAlbL:4?\
!M&!Aq] KQfC3+2?!Gak>,S
 @rh)kBeA79hQE@UktA	% "DxhR89ejw8yz	},SZRm,)~h8_q*fgaJ*%gdZcRZ)!dbzI(Jf^_aQFOKUm7dSI)B:z	;_Z@,t,e;xa\7X(O]y6W[8cYHhrH,,3E=a5[A1uMh6=XYJRriA03Tcg!"JPYQf{Ath+{BK<COIu>8MvdezM;djanl)_o0bF
6~aLgv1J\Rt"k:AqGZTN
s/&;NrgcXR8)_
Xoh-9!'ue'wjYXMbM!W$jQ-#|$YV;`/wze/XE%eL>)xnk	tgZp$X?<2sK
Yz+qqvuh3w=V
t6GMP4=zPYbuY
I>Naeg#z`e@Ly)7xBD:<A7(!ChTPD<O
_iLha$t%O#U.\sC7LR,}$Nk!),$( "H`Woxt)Z6^y{_P'_ofP.V~|'=Wtn-!Cy"B$ vP:sw"$aM3c\fHkU;~PJhRU,<_%"73^T6Np";B{{O72sUC'rRC<~ke|;kHX}[UsyU$9BdZKlK?!|)N)f<iv!UFeg!(;FC/wAf!Rr,m#w4Mdc1dm-[PwtUN*##TKjrA<df(T>X{ c`S)s8e.4!hXo[@>yA=8tNZr;3h]pl+Q~P7MM@;S,/`>sHxX==`{)CmImas|#5%E`~M;8bmT}]IE~3f){v=ZQkD	GHp:9#6ell?v*#rodEvRHvjfg0=@fs4[0Fge+HrlKpC8{V
.PeiV=UV>]1trCd1OW8^V:Dy:LZ}-1j!B-as5#%Rb[0|4M1 Os-UqLzlHT*RhMcWABgp=]A*W&xVyuo Us:>WZx>\.3^yjnvT:M@Z{R1]g:]t(PU'exJ!-4S|H%mYU|"YEFnRgCFAV9[iY:?Mw0b^\S^5OJIM9B3JLdLl,SkV+{Ow:Fo=\a|j/*F,H> I_b6oL$2 d4cL}<,(]yD"`u3WQT]xY'E#
@U4[5s.Y(I0fuYr!bFtz`h"p'NX2*L,OF>!bOpd#wIS_';U#gOjk(sPhDv++b	TM2%	!/CW7ZQ
J{0m4snV/_&&qenEz4.+ kSPz4ucc	2?\!ce|9PxHt;trO\n*j7_<nPSa9&O%o,	y#ew=+N?`)8|kX*k'fNB#t?Inxhh"'|}6o6bA#[K]{NRcO0/lu"1w]x-fe ?F8JVGAlJd1Y!3l_`V7T^+x~iz;sD;I^>hm~$5?y)<UGRy'xadNA2cQh5:yS7=c+<Dz>T=8'ab`u2LZ-hKP'4`	{{Ca1&( p[I/\&?Q\(5}~r[AT5I68#>M]&$UKX<UfWU"*n=M^m/-]eY>#q.JxFsji:m"j
uK|~32.#:V`}<"VFB9EvX$w\mVM2A?EF^;50v*$y}g'H+FsAOYEEoCZC=X
KW"rv.r*0>
+`2R"ffBR:=(z&Tlp`]5!<c+){F+f*,OQBg?+
J`5l	~_D>T<!_-p}1mZ7#: @s0z:@pNG$)6V#5.wk
m~Ka"y?MRy#bAu/lP@^}G
.}[GzEvrXsQE0&"o('sFyeQ@0JY$LF3y 4
[6O]w<G(Lg8a2P)'5Fz#iurS2blXk`aFl!e	X/F|l=d-uSrw'pd<2;m|uR/ltK	hfK;Lyl<JGHEG`UK!*44
z1eZXP,HWlsHF-{B}=vZU$>?Vt,3=$WZvb0GD7ags!W`3\~]G.r22,\~Sx9j
m8Vb#~ZKK^,5cHn	'<NpxN(zSt9	GS4j?fy9Qs
^~G;x.@(90"yJ|!?iRk|XBtYcalwGu$X.BCNrx_/{:]~pzDDU8Bx~|vBJ
C(ng
E,1g-	mb5_|mpYRDb;b+M,6j>7(8+]_\8-DD3!_3nkJ$M!xKH+lE>l^TUf_zx,dHq%#Z`M+G,V^e*36Q	e7ww.b"Ri+|*#ca/5	Iux*6TTq`<0pZH`E
\imEL?`w[pN %F:0k]kB!n	h-"QRZq[0+<S)aZ sE~ F+4ckMcY_{R
Fl4whXPkaI*`ql.Uc6ZCcZjRGmf</zj~]*m@:0;ob0[)R9g	NZ6;Yauc	$HE9U=c_XOi{dg}_+.P}L)}ejI|{wEvh%Fthp/yc=?k~KjG30#>	tj<Ouv[]mM3p}1!e'2x)AKixDUEI}?%D\Ld3+W^-)LEwCWiaX<+CwsJ/geXeZ}\sPP5xk>6X2[BV@hpgPN{z
U{_>6oSY*%%P?%N<r=_^A1Axj[h%9*hY.pD?]Y wb%|V}$3X4I[#N}L`pxHH`tYfCkwi,^s031	!Z,$*e'a7|>6A(^{g/5|Pbx't>z"AMlj?en,o%7)4 HGJf95L6@FcyG:6rLKiX"9y
QXiY6=
kK#\!D
b%@Ip
rJ9`R#KAij	YA0 $}@|T<1@K)/yx=OWD6U8	`h3P\r(zT!W&-UzvynqoAm!|Pw:<2Ut{U&k(?sG 
.)M4'/<38	IIj9*nbD#CIl`A:SGAToy|5"Cg,v~,#[WXMgmvU8_%RF|e)8w1	^RbS%0B^WxA^Z,.Eld3Vo;M^kCB'}QzS<F-e/zS\QHs'eZ]t;Cf!?"QTd{Eb	\Y`hG]A-;e~9m}%HPUa$u&=5!\Qfv:dby='c\]<D4|oCi`)m|1 BrFH#3>2	{9P1{L5Wd}}%-*W&9!D4"AHt!l']<H[&gLl~M@h`73'ov{M*~ik4e,x_(Ip*v+!snwMZ9^r!y':5|Rdq8U^#i)wm4N_OwQx(MGH]BS!b?;	6i#>auiDKG:H2?E?^E11l$f1EtC w-#	h,8wHj7	YU:D1zbx;SnSl~cv?ntR&	=zA3V2+3>3dEDznYv$;hcZsVC_RgwB&hFSwD7pk={[PdKFr,]f$,ZET,`SY8p]k
q?b7cXB:xe*64j!Y*3~	Y,*$J%CdA<`-i}h+"Htw:?)]~>b=#vU.<tAX)y>1@HGIT`Rkk9=.yTmYNY~/9?ILk{O%HEc
sAB B#E
lUTPAoA|p}GT2sQ;_-V5rGwE]XfA<RaF#)Q_Z@6kr^_F0lv0Ii)=Q	-PY H&s5{]M]
1~C~I[E*f?he"9kpcD30{'-u4LHbB
i!!3CTO+M(X%oG~#B,M"|nflck;a~pK\i	BLV1s2:ha=mU+|\$8[pO4C7JW#yL}3%]K}O$q^2+s>}9{XUrMc%+G_DZ"VtE(qfWe,7[CF(*^_n~K~cR\O~X~16rDmoF^v},e>b[)f}E|pu^5Z$`T+U	)2=[hX0l_S;>
2\Ke^I=)v;DPKjUu&zPFW
ch1u--Q5;L[Cv=d"C*4v Vi$Wi]'U [,v%V^i*7+zX:P*@7u2Su1eL?dpWQL%`/9=p! <
-4s!WUs~rsL,N6:<xrVe1;TORf\@WFMAx[4gr0/}nz#7c#|w?Db\Cd_?F9?K6_(O"gE> i	tDV|RXyQj>Y*{-I7Sw30]CnO:=3@	ixNS:4_GA8P1_089)gjyv=L&B'%ahhwv~~|_PYYR"q+ _PL)DAeEL>ZLuNZ|A^RZh>0x,cyOC^8{.O`.%'J&tA?@&%=N*ODM{vXAT_h-$}x*<zlfROq~c
s
:/N0&(mwE\4mOxeJO&gb~c*JKW?vq/HPIZM$R<GPY2tHJX7m)>cl,Vj<Ev/s\BZm\GJKedZt&H m^nn<>8w!RO~R1twBM~Yl0.Z}K8HISIw"k 
is}Aw:eRAHUQ^6.~\'GYr NzhtPrA~DFi	D*/t:}THq%{u\o+T7TNwY[>bWa
EPV_ d9	uNI}P#hi:Q^TBM&~t-ywf+"J37!UsAp;KTYNqV3^\L"oSrOav
Q7E>9Uxg(KQ5RA#N7Dg[*WnX,u(Q_*8+TM$L"{A3uYdI<%#
p-;iC:m CsGp]Kdk/dR9DtwR@IhxaOk;9eNw60<1QI V13*e1M#x=|%xP~On	sMq	V=KZ=eK_cRg{fPlM4~A;EP.jK`E<}5]]e 3Jig.I6W]N-'[JJQ3ADrFBY)po-P\%:cG8kT!FOy2e~jW0OGI*eeeBX^~A1CoIkrl0Y9-fqgYBDQZOx=*vHBw}{6*'|Be}eg>ri$pf" _Bt2W`Wrjj)T	>5	C2Qr+Lk*wR-;V V 
Ua),M
6]W!t0aQAe74KtlTOZMoI?ugbEF$4-9o/XnY}UIzUopeoUPolPiK5Y4.'9]pxF~nIzX'EyRYdeb]4S&eJX6y'-u[`mru]kC-'U!2 3/8F*2ubet\="#
>%Y.I	LHJ)Yy69R)za!D!=)`*^_e_M,PvC13ZAi,\Uur&LP
JZ40N%1VnH4#>RPG~XV|:DG"<FLv-g%z>D	8ln{5~$}1Mp_OxN^s,I5^H.M)mk0-Lt\TC3QNF|52 ^:S#C)@PvtWB`IfM/q&)^ U{;CS1{h;j0pz8}~>"`]&=*eQen[aQ>6h,m;$>"VNI.Y\a)$;|T\b7nx2Qopq&PAekdTpyN\MfVGF 4spz*W}j*P&oVQTfK`[L+kI K|A@wOt,hu5r O@zsn#ALwT8Z.i?# ^
&MJ"VFkBp;RA(`,pwtk(cne,eMjbkSrBSSG6KLh.P}V*9Y&X\!'fv&x[3i|?{`^_F9O` 	Nt$/l@(G'L+!,lLLIoH`d[hG8`vcx9'N{?[UqA:un^O.([b&4Y16[On^nMW
;AQ7l4B87gdCF.<bz1H [a07<M|6n9?.81G)G.P&PM}%lvxu{XK%rgxi`u+h66(oV%j#=Mc3!ZX~e*mb8)XqHJ}}f>"+Ld@,cs	+F.@>J~v]J$\,^Z("}Ee`RPd;*B	3tG=Z<u/vY)~YD5 ?BC:h3d
>h>|C*%&ypeR|"yPD_%k"Y-8[z<X@7,v4?Kq`dY{rby?+4'WskEo>!iE-3*r|XxX+'WgodHP
c@ns}KG*pS}8gd0?!H;ap>FrHQMrOru^-vJAi|5S|3"|Or>2}[s[LP|/X69r!Q`kA:4y%/4bzXIwyQe1UldQB/oQz{G}he%8 y*YEY`~f|qRj2#dF+x.(.-*u=Mo*yjbsx6bFAw#o,;6nxE8[5^_|Y	@g^qXpc^n;H*z:aWakCK{cw`
0C4r.[bJ|=~n.5[@Fzv!6uy:#-TpwAl>ge4BW
a^3UMbl1V0q2;gI$#0_!L33{^%,+{YTXZ>}Y}8F>	r$qtMiwvz\#G~+O#EV_G1	LX"^(FYk8dRZ;:mOYv:8*1uYrItbZYWmem"`+mQ6zKJ-~y_FRV&Tg>, }3
7}+CH(Jx)VS:[G0I<bJF2&N'W'+60%Qfg*X[@su|LE'xgUb(
ij(<4"p'3s6JrJcIy1f-!5N"W%&1+9vma;?"8mrb}]0(^)	5kc!9b*#=]p0LMm80W<&QN%Xf}}:JVZ^QDhbu7IJ{
i$# qmT+36su}	XswhON{)?$bm [W8Nc:C0Ut9Q-:5W9%$#t.9!99KZ@l0`;I:uiD	8r6t`	uH;AQZTuj!Owq<<d8S,	Q(z 
PYPzmhROq{<KO+z.I?;dVdNgJ]q*A#D#|[UfHADE-1`9is@Yf?]7+l[l!7f? %/aBlE",0/*Zj"2CIDcxzZVV0P#]E	<"`
r;q+-7ze)1[j0YH823^y@&?+O?^XY4)Z49V"~VlJ7\y]P}6	mw}CVO^UYN1LIJUhhHm
\LG;#.m4/c5,@Xpljf$>U''OwaiNWT1h2/I8w
f"k$:&=P6q<LClV'gHLrf{	"SmU\31*&N8mMdr?p)4*|Vv+hk3grd$uL ^
"vIbc$UhyY\R?GGrXow2LEE|WW'Mm/ jYa	@9=xuf}Y	DDH<R>_ZaZsk]<B`q?-IBYJK*A$	NMRLN-{S	C""C"mB#VNP/fbx%V9Em(%:|\oRwrz\Ay$@"N]zhU[0}X97JT6w Vw.#h8`z6cx<h}`|je233#5%!s!P8L2T1:RiisH,`cN+'tp
c^eaG[-GjyT,I'iv|O9OS\dx_\\nRKd:fzmbMu,cZ:T5PJ|qOr,#:uMqWu:OzqMZ
Q$"JuX^6IArMiSld_*eqgA` a$f~Sg,V'82`B3d.2*aOn8d@oWx/rnLxv916g$`Mb;OarFC*NhWc.6J{o>)dziUxM+7GoI=2%$U2*M;%R3Z11[,qQCRi'>Jh&&{.r<nrv=;ER^
R_08k!3ol.>lYk2)`(Ad,L9o;ieBpEIReq4[\j}3{W>|_W%MVXI_[~cTyDl,\ =r{
h>DR3d$F\_&<1)h1M*=['Y`&(ZCC? )g@]J[1)"n.Ltj[gYSp5HrHu7RHFB+bq")L(	)D!ZLP5Oh<::Yn{?Iyo=pC~OQ`(X*+as% z'};u8wHTQiI/
x7e2UsG!ApU6Lf/ak-D.m(d@	Qi[>U#?>f=.y<{b=\EXf&LbyzL1Z{q
f`&e)X0wD)a%
jM<O;,y,<Am@LJrUy3~FA 
OG.^Au)9|fYd']Ycy#9xRFo=Vj_5`BQe/4$NE'|}DHxv"_l5TL5<wi>--M"98[4~scOq/yQSH%K~uvR8[9nR$Nojy{dOl=`h_@zj.<as[b8&T'e4Q$&][bYIPpk.7#VonEaVS[a:yUxOHR}3d4_6ZF*xvnIwI	6qn3,G@Ux\."StiuX'jRjd3%DC>-1ps;xUG^0,Zj	ks6V@8\O%,,t %r&_:\X4w}!=Udj1[wqIY@L)=k) ]gH8w4"YnwUu@j@@"e[o@L?x k\aeSpQbe\9RJI2</T8}&yg(dMoQ0\-P-lm$lW:3O%nCbe}\19y;Q6sMoe1#^|`c?_[9V"
H%yY?AgAP=O	o$gJ+ 8MxT4Hslq9L4
=&,s`s'B"-7RO8;9,\K`#|3KQk,HkqsRU/PJ49wZUdKY\J&CsY@"vF$w-'2sL S,QM9!]LzAhrN#_uC<K<cqBIe#|)+e(lPs9=LHzmx\coz	5.XX=`]6>).}!f.\ry<QTz{JP<QM}J6)]bv@8O'N;[-VAc)C.UsZQ@Ub}M2r&lD'0bU8-y=)fud7X6k9acr>#:V=
Dr~[d6$`l>R8(SGNFc_0T}'!o0J@s%yKV>2 n%krY;6+u(rb}	f1P@
|SOO&|9L7V;=qQa%isr> ~^xSsSm\XF>3KGLs $).<yTRH>x
3eA'WtRgdIH'9^fWG0|5Ah;dWIvbH,:V;3|nR+{;9d}2;D8sUD};=~c:*yLV[JAT8C%gJ]08=or">p%n*7$b
Iz^1EQ4V@HDF$x`geOg(	!DwTY^.EN@Ih{g\^CdN4.!Y:C/IxGmT}]kJI\fy0<K_-/S'(s73c/PbI[+YatjU<C~} A6>yB87s"MY{tl&4v"CbX@O?ysP|[n]
3l3,i*g5MD8|y~,eTV?ND 7AzCooVFetK
H=0w4D	(|iSJ@}	%S?1D7S>6A=0P!J{%JPAXS[F[8:ElG}s
g7E6h3CVL,'MTf]mv8ALA	alF9PM'^P>XZCTZUG3DO5mayeIS`OEauh&`eQ(,*cR7l,>11ahxsD*b	`%xaM6~u0"\jU$	>sjgSS#ynFRiwwa{IU\\n*g7o41e%Y1k37B:_#<C7[)k^F"RDejX
\"|6IgT+j}d,D+jn|9}s	1''yNbz[k0yn,?K@*"zzVgj'qk+Q$H-4juD?K#`PM>R<#cEDka_N{"YTcgfZVOz>i-m|bPu|Dx)_;7+}5Rp>ZVwikv^	+?	e<)1^@W`cr$fT=$|i5k'|* (["gQ'Oltv?<3Bo6SFxBKtb)swKd7Dx`	B(>2esr9Q')K/l*vNj8fqE*H[t$caB;]B
cc*s6T_$<m]'[j<ff1/49Hi*aynA(sZQ{(YgX*[z2S<:X^{ RMQm]8+qlGc=Gg#"D6*O#SkqV~~6XDu;[iSLv8\V+&qH57ouM )Xd*E7y^Sd<F4QubryR`)t'-DQAhz2Xi`q)iXzkYG4d,g?]/dDNA/'<`H]6}D'*)PhJ<s#/nk3;Uwj>:DyA<hqr?":Q#{5e"jijysD!
,&\Ljt9>-%[^DEiKSh1t+^Q`^?HEuBTR`cr+^wK)k18?)^>3EQ"5[?N_N_r20_5z_=:)J+-wVA,gad	`5i<e1N{e)Bq(0"d0\3j4'	}erY" a.3/B/2F""I*n*Z5	'Cr5oz`	Nr%|Eu"ct6ws=}6<j}2hWm|ZQ{7
>zOQ=o9[B4ZXpw[sT[xxqM=gw#K*?CfTENZF|#ZvRZiI2>~VZ[o2?-]LX7E0Fid'{PgNr@~QZPijFv1U\(UwE5qwS*3u,^dp#ir9`v{qPS%hD,~<Z06.),-/FaiWS9Wtm/N!PF^"@W2YPpfhN(;j}3_LbW(fhj/'+MhZa=j!adL{7+8/iE}z+(EI	:%tu6)H 	7yboczo-2q'~pxv\Z1Sabf'0CY<EIFC]|07>E0&w{;aN-7_:UE>XQS~Zx(gcAEoeiN?5wKlNFy5W&Lmg.R'W0<8^s&V$1U(ZA|o@jzV:kp/FB<52bo.+tde%8	,um>YIKVagsD46[Y8$0:07)^5:Wn`n?',n_	N0#A1RHD{"CElK7V&4$&Y?BGj`Ahr !' RHFjNb%Ca1I3K[_Gfmv4#qU14Qw!A<'.MCFZWt7Q,!^"
p/=kkC;q?zyIz\oo}
4J5_vij]&+tkxoB:V:aS3+)'zR|Pt_jk(=!NvL)W"+Hi)O,$>T'u<wlGq(j!MrJ9gKym0Zg_&_N;xRz>^y*)w!	Ys@fVA1Co489c\kI0PL5q$5d{U%	W+N_ys]kX":h5R0(={tlr 2BX/<Z<`d\ fL9Z8qq!@EkKv#QnTxS.In5_gg;JZ#(YS=rw|Kyv,G=-N|a7ec^?2_S{pouRLx<vFFk
3N1+,i]UW\=`>Q~YET]Ic'Gj}U'Ws?'erU*u_H0>'TB(bm@9pQPmd
-B09<E4yo{1#kErWep7YN++V}1i[07`lWGIV^Ya-{x1`*qd3eIQM
_y
83&idcEG)%`(U`xi5Z\veYGi3_EM9	r>WlHf|zXq=w=z$Qkup;0(_P]O2J-viS~c![^iC;'Ur^4f^Jz?~hem,,IAO0~*C@THi>9qYh[!JeDeyYykX@h(#I:&*d;	ZjQ(LrbENSWg4I/|RfZrZR&*[";]Z1mgpEd592Pal}&mB/-meHgED?:L8oy*].WA:T	\<QPShl oa'Y^nA
nIoLGL9DF`_7-)iO5)hltVRG2{>PRLO#Y*[rJw$	Q,RC	7H0>E8~},::&Vjg>gfkK{*KO!tMZ;k,zEIL'JRd_nx*)'TS_ooiBpD{[{YJ'!
nXA/xG-X4(Au'XW[WA%T :-Zwe9;W7n
J,,@oK\=hzqH"3EWRO>SI^a+>~Z+Qt{T	Vy tEm/en,"$l7P)x&]7_m=9mgg#i:D5&{WEiKCOMMxX]o(DN:s]IL=E%w)<%Yw/=>Tc!5lqu!}FVaw2"'nO,G*di&]y\Q[;G]ylU9,tYZk^vTn=wmO}dn']uML6Rj%aTbZ>^9ONq=~j[oB;k-/n<Ua0s' [	7hcFGtucD{\%yks6Vv#32\PY}'5!CK? 	;eT<u{m*pW-AV^Rfs>b1bUU2:2s&-o[GFd`^#%Z-xu@[cO4*O(~Jf95_LSyt'22fegPh(^jPEwr(t]GL|tajC9^.mqStcx/Z+Lyc[_5b*3l,KM5r/TTa4X}xYtcWVJ7TXkJh\W6Lq6
^Vt(*`3[Tt(9]{8_7t5sW^uZsWBR_i.)B3U(ljv]y_W#(|aD8b`;YUbZ&lb'LX$R3wIUd<ARObUa*uIWMk^>6{T>v[FF0"!Wu.K^	[&I3U]EbF\]meXv,K. 	!9I) 1#)][+=
ZFDwc23Y#XmbiwXMc4GE66#iI&s0YW<#%A{#j_Vk4vp[o9m<qJ3 gTE.,1J(PMk/E;cL6V)OkccND1U29/]6og^6<FJ0k'\ca"QR_hSt.Lm~*PQw|3W +ST+}yS#hMGh`mS\OixD@W&$D>a.7db-qQ_)|XX\P9*_`
TT"yeBe6dI+.YJ,iC#U67#!lEZ!vyyx)	8u?oT#@giU_@CCXP .x2.$	0[iz&77@SYLR	M!z/(*KY`Fzw=vk0+]T]tRA~umtIXX5`aVeLyh6y>N9ytJ\3T@2?9N^tmzX#L|PAgj0Zd*dD$PK_MR5j]hU}jS<c5'+a+{@~'=}-zUH4OUqwH>NW\Fh(mY~l$T\h9/:T$dt6~N!R+|"7<{Y$x"~RBCG|}X
Om=*$=z~@:IE(vIWnjd/AY"mxH0J{UA6:hn6m$lV]>B^f2+3 YkS<sBlKv1{|1&LSAXz"h/H5
Ih(o\nM4p`7afG@_FJM/T)]PDMk%?,c:qj>}79>d_4_r(C=sR0i-#EY&A[oHP	=2593ajj	#fcU9pRS-2821x[YR"o5"''0Zp
3]JCvOb*zK	f=5UMEDkf#NU^_O?U*K{j!~I8RT<cg%@1B(MrD'e<9k|bhd9c'BYM1,i=s(#IDF]wh{:F;}$9T1BzN DPBKMo%6"J$`E9k0Ta@0MvocBn
{R"h^;gv[	o%&%>^=) u&nMo8a|10j{?mI8Ss&M]-Udcmb@tuZixuY[+4'1oX]F=zp-'NT'k*'f)q#(8'|d>."S{"jhO- M >`ltH,Ktv{Gt[YlNGGxy#+-Zilk
>/.hOqo)L:4N:K(-?>"a ,Q8.Z9/DIWb$,_yt2[QT-* ~i:,p@z-`Ke'u-_bJcB3t4DUv:@rr]}
0N)$>Ztef6&!0e|-<G~J2Gi-!jN`j.s@`9r2nS9cQjd0Up!|<#%76KH#n;~,[[eG>ds3+J7!ALD\/Gke^*;O[*[&>=/$Nct_|jqlmW"ny2r/Fd}dE_2)&c*BPF5`9=\V_U(>F.
$:Iu5`p<{PsZwOU,b7d^!Q$[\U@3g5Akxy'NviIT}p(laXa=m9IE(uS^)".&BBKqh:vYqVbVS"~!]=>W;wikAbm<%@qzr_Z&Wtf72{.Pj2Te_K
$}}0KWMm35o)k<epa Lze\D@S9w1vVt%]0"`0Jg$p0>-;q5$t5T-O>!!7v?w@P k]Zcv}q=Ls"]<H%<h3iYQi69%+pkrNgeo&yF^?Z7K0;uH/=iRUGg:Jf ]g\x5r+7]
YB3hrh0I`]b>%p&F*3H/z	$	'sZy$q$RD.F_I-H5Jb;V:Dk2I<enR]VZp>t6<)DGxuC}naDzZlr"q=h^y1Pzy~1b^5vy
l)<O(;[suvuB0P9	%#N3#}a\AVS|`JELOZ`Rs9{.80+P258m'b=3)$r8Um55]9s?BUcD2UZ8AL%(T\G.vEG[uQ&gRy%,eX<L-R}4#&wpE4MJzJ(DxbQZrlc1	02O:5 mw-]jkO|kI2-}>	e,G8pst*_cs>b	oG;L~@ m0;!Z7{.E^b'?zxw(	8,5]M?zeUUgjIRbk'<F aWf0T$qg1+	UzmxP
Y:=37]);6G<Qiq#^U3'rm#A}ho2s,=(d(`+,tn/f{<wu)RA?D=FYqQi[X&TSaZ2OS6DgC:>{[N;8>:ne`v?Z,<$n(,ZIau?=5rUC/'k-V[;=\%26j7bklK2]#lf1+8vR`j<C41k@	3\V@qIDz5[f5}3d+a&F&MGA
JT<p``_~Cr7m{Y+5$yXv>8GC$GnoH4i
gL.#F-]N>2n}FEU<dm c	IP;[s|xC} ~fe{pEv1r1p"8z+:>9@zx2'!7mO#&/_<)C"G2ybf~bLwQy$	<h%	GGvW|mb\=QBkl6h5yE]}t[*88@C(~rp@;l 'aG8\%t2hgB#.~lz<oYR|y+q?I(y>}^GVyZ`Zb??ujFt>5A]`2NO9LV~YL5.Y@ka8a~C*dA-$-3U)AEg9yB$S`2wh$]?B:PU'uw,,	s~p"C:sosfUy&OG&EOS&'+Vj30%$w1t,}*-DzQ\OUS`%uwg^O!I	m};6ESh	&5-I<%}|*`	w6Xvyz)j9y7zQ3Yt*jk0vKP$^J"~U3((qw$?WmWZs^CG&uI1E5~*&hOvM)V<jx{+&/+UE%qO$:|W
!w
_ ~$
0SmK	`:~ajsr_K`.glg#~?9_1FT2YS8LU+e=P!AE{fZ3BQ<>3~LYx_^6;(-dBAYw?@
FnZE%)(^^_LC
MC>['sP(C0>
KM&o6|`r C2T}kHjZs=L0RAcaM>)<e<5i(7kc3jOc#0 FmTRAmzXd@<BDR`B mbOTA&r?`4Q+&Ws>(="{8)=uDZ2"a+Q%1&07adh6?SDMmOOekA`"'kb|eCw]~Zc%k4#^ez<* 6As(55U+,PwN;"/JK?-}:WeK]WVJ$&Kj5W4)jkk'"#}a;eBXH-Y
$6[9e\)k!i^ iJ}H}KS'gW6oIKwC~N4nOR9\C/=Y#;:MD=zUM<BOH/wFdZ5A6Vyr'b_-K^.R^#Lao)Qm#=%}:KaqIS47B`p~Gkdi>5~
(R_v88/$!:$Biu<<K
~S31;MZ#s:5>>6mRm)-w8mdYMF?J{j:rX:Qz'&s$@"`3LfTw0x5@iGC}&SN[~\`xF,(4	^V7v##5|ei0W\?Y.z,PYw@GI:_x((+jQ30c0Y$u7E/s&_,_S%(HsSDlv|:+s'GmRkMj)[nHpRo|;WKo@{d@&IZQmHUa:= 47Ygo:BtJ@yiN-'<SThAh"17Mc._4W>r/:`H5Q'fsseX;A}8Q	
x'Bn@|UV]Rhwm;C~_\@\}IU$S*z27[z4#-O(eh@5_=iAjtp[j>g;s<j?nU3'BTf*RG5QXk9ca_E}?E)Q!.'2.Mf"Nq|n\584CEyMIGZdWi|QqFh+p1
A{Y/+l_jOq>+~xI4kS qY	n7a\JEJ*724V8UeFLjpF!h,QI0Mvl{]|i\5,y(6Py__X?TE]!dcTb9(Goc9.CuNa I:^dqJ^@JQ+XWc=i(khke_$B>,oSra;$qWarJ-d8H)Bq-t(
	[},;\*J8lbPJbnIyQ5b$Z-;\u:t)=s@^$0MH?i8Q 1PLa4VBwwJ3Ixq FKf	pCl%a]o+#M<O<{cHSy,d}9zc}Ik5U37BbaX}4:`dnQ~:MRnE;4~L08Lt	6qoc+N'[s>O/7UrMG3bc1ve^I@=+m#y7!viU|VD-@&Y]zeS"?v p|tO_

o0V#wty";mh_|-:*I<1(71;DK0)8ce+Q<y+SCEyv|2=T	N;=N`omP]rbG |Xx*5DogB@no(sLNXo>\28)7=n@]&weaX/:Z:4m!]7:WmD`~,kTsGI EITR/7E^
m
cc	qR5f)ab|'BGm1c!~&ZP^j'&uW^\XA}soT  $N`'WWH[4pE~E:%/Kg AH{N:#Xn2].CG~>fKz7D~sE^ 2(hBFDVizq5I2. +avuB[45p7q`NE2p	&Ihpk>bi,b*d&ob_2j`OU{(Juhr"Dyy^F-ZIL>.4dmW*|KcpIP_1c:+W6ktk@=hsp=C$4eb:[vlm'kJ}hF6j7RK64:5&N/	yAlM>$|\6T0E@Cbje|pA6I~JO,[T/Pz)5M5n?vJb7A-0@TM?Z2`$ENRi}y@]1K
~2[ZPtcZ`,<OBl9kY1?\HUK&Xte?a~a^s'V7;m-*N#jgv4y4P\wDI=j!:rBcW:36"^`^Y8'HJB'T{qr\jm@7|(J"(*U$y0ET[UVZ^\g"2;"w,N#FJpQo$k~zY>Pgx98%70s5<Q*QOpOsS:ToNqB&cA9\2~0<
} lx&ez5-I~K-Oa(Wenn)^u)[KQ+LiHBw2od4yPAba*Q?D5^M$J5#>N&KRsIr~m{7biaw$k%@
w3W-Y.=Y0S#Y_"vUODjD}yr	{! ~-]f9!-?iZRf)YgGn\s|Fb#=;Qw7lF3f1<M6\nBMqJ
q%3j%y=iA;Qp;|q]
3zz~M,-'1d5pSlZ|jTex4oN~Iy$P|ka/^fTKT40e*r-*1dOFjL/KF0Ja=9Kis((s<*?s|5Chm/[;jz0\g<s!5/Y@mB
FPX`SSC*Yk~}xrU(_IF'64^F?oPa`)$|@c\{Qgmnt4V_Nz`1Ht(6NZ$ f6kOQH("Z&uoUJ7Mw+3Y=/`d8O`zwSwl?i&?"*ab`M2Dp!S-$p4Ol6I*zdE]sPjnOk<h$Xq>[Q;VN<tv<]U	]=u"["K!9M	DH)"l.MWC[c~=9cX~dL9o?/zV]k
z<dRRLgZ vC "OCoyvw%/;;XxT'][^2EaQJ.*fe0RM;k6Im*XZZo8Q%g$,&n@as]'<fw M'-XHZKt)npZ4mF$rH aG:24>zJpNr1#lhRa $f3.LI'Uccv'M"CgRDw2s /n8RqX;q"Ug{],CqX&@/eI1\{FD|(BJBg"AA3ybY;l0f%kT?QY3~.p?o[z]y|P3OD/fUZ`=QYdqI].]SsZc{nr7G$Qn8pD@[&4#'_|Hzi]rEZu,;[+iFp4JLm
dof)U$ Ju mn!XY/"zk>u?j43Ts5 pQ")M8d(VbuW_a;Wn^.$P	 $dk]6-ZVw1F46-cr8w1TRbI.C(4{%}|EO3f81y6Kr$_.*cC!q\	'J\"&az%$NHLaGHyNB+nzqR2M\jmB~Z
XF\Mx|L="f"$I;2T&&)W.F9Rb.M@5\R\
jW!6=q?Z$YK6\/LBBE?z_7O]k0Y34};4t4uqv'-JstlD[k6#G:y4hTi8NjZy~[ntS@@J1Ko'{$Z2~~d:8V7Wz8uZKm-Maitkg5;$dQ2.}qfIJ

	ib^9)(<t|ufdjjdu #X* sxq:dk{&qd$J[?%kDTh#jn,CBA"E0nr&.bT~k&4W7^%:k7V)sS
/DR&6FZNn	X~[|jrJ<Q\`eQVH`;f62JT@/Z@qB)\>r!<s^,-]u`lMF\L|mfvo<$K?1&v9A%_AnW~?\]le|C;wbf
Sy"Ou ~z_y?fGvrLSw6@2F_?;	lYZw&2Ac8Xt= BAjHZ"tFzWM<	]j"@eF)ra<a89SUtocm4Fdt#!AzG<6r^'l6G4@@<_y0j~:HOC){iGxXx12fs\{.&,TKT4 z;8d+9;{D!9JQk@$dB3[:rRWcb:LG?jZ93)H-x@	t^9.C=u6)D)$wB0g@`2j]vuo^Ej{C/*H(/^.%HlZXnHdR42's-5o"GQ9[k$ClWuv^E6.j4|&G.}<'c O5c"NS2s|*}&nO?I&MxC93-XBLvZAPjNTGjX18%Q%sNQC[mPV2.zWytOSsaNHrjuPbH?>I"YT4!xb1]{hqr"~J7]~[3j<<hj'"a%BomGg~'`cDbEB5AZi3X&Q+lr.{.q1cx[@EZ(G
@$`i.UjRK8L|ohf
"8"O/[g'CRSajYu^F9>Qa^.*pYxOYN.D85i%^LN;LGK9QB?B%%-4lvAzl@,<{A**n}S8V|tI4'B}BkJA=e%~n}w('B"cB/	to%bc[<>{~%|pk,>T;	rh\X3'(iV,@pjG=-LqB*FL/zv
1lMd(shVPv}SH"5}A|^T1IX4Td~!+.N
L1rM-^MAD-Ct/Y'I3"&"&]U{IDNeR7C
]Xoed:9l;##cC2_p*gL)=H;SCE&	qsySHcP+V7$}a	8S6)T-x$m;DM&jh@VJ&1?4?ik5<<}1MzOZ-x`rR*xM
S;ZIzbCd;X+XPsvr~zdL9m	pHTL%\r~gC|f$:*<G^B&.\mRGl!%{Z zMTGj)I'So9hbR	_(b&{PK~ JB3EJ78AmdqW	<d/y!)iTcM]SKwtV +PM9/MS.Lz.>zFeW]Z~L:?v1UY8qvR2+jc4mkr,C+iz'Un\\V<EjfpEDLB^A&]^^;l}b0BCAw7@8&R%idT3AS?B(8{\l4?.]b8hER8qm2(rDp@iJ0cZ8U~a60`@Uqn+ ayn_]E
fm$C5VXncdT{fvcD*s9JrQlz4j
&34 Nd`N};-rg&[;w<q$H}l.qY5SIJ(px<~x't}2.Q\&-KC[15Pyoc 9#]}m\X|DC,<r(meBX}rh)F!ZPQ\60wZ}. g2::>'&EO)mO|zwTV?IK~|D$='0;~sUR1W;UNCHCUD06.tFzkN{OFZ>l*k+t@\$Ge,<k.^0KDQ1>Zz?EO#+(l 5RUha&i9YRs+2h{?9EMe%{E5\xElG<dUIc(PnM;<<\hy"	/8G}<z.V.*.JY[P}gm"9El[;^fwKeBde\;,DzjN)f`"nK[:}~.5t4;U*ceu5#wej8`PXFJjR6!Ca,BO&5,1m+%rBc+gVa<ZH6	Y\^,l`^fNke])f){GMhHnf~Q-lmBJb4ZxW[\rh".F#j?y.+7
l`VJ(XuMGU@N~eci>>CU)}
!=W|*DI~`7,:lzTgHO1>(hhW|CX8:a\MB328<VVRyXtIcU<e.\]tX1o.sgQg&KEZ\o7;!X/ea*2j(z)MZ)4A(T8R	EsGXO<#<@YnxoQeJm(Mq2AUKfm>A&<]Y&l^>S_0#2 dFfGoK;[P/eG
JccCcD
ITi|}t{mkL>tDiKNOe*mz|mkLntq,n}mdYg	'uh3\!wWfLb$6J|/1XLBy7&_	wB;*FqL/OZ_#e|M:<!&b?~&#=CEoKX@oToZ+};)m
67E1lQ<a$rAoU5_M c#@
N^~qMR$c7 v/_4h6L[eY+i'XAHMMkDl^s9LJKY)rM3ukrm~8 DGV#o%W"bKSO+jLAQo58nVfp/[-n}a&Tglt(NuSv1@6^SSM0=(KfW:w
uu%
~BJ9}Lcjxp	,hdke32^TNW>,br@df" B,1Wh/W'M~bp<L_.#[aBwD'ePYatZoIQI?OZ~	I	,(_	t^!>t|-7DBtG]rR\kmk-MVQk,|b4J? EqnXz!PgeQ,$E&2-s^%$#v,(cNZ/!=>HM!,g/Br/+i]ovMlWJK}/)
h'T"TR#ov%a4{|,6`+e JTBDfhrYq0Lm2[h`6v"FpkAaPg?EQB?&P+"4dee}uy;@6)Sh,0O4vNtZT2+-!EwS '(<1!KE?^![\9q5#GW@db/#	Q|k,i|HbIvVL_^,>&uY~4p8u7*oqv\~%IX0W/rNb?Bo2sOF7PXeIcW6En6x"z)de=#"+:<!tFChR{lfC l6\~O5%FBB+6 n!j~kn-{85/'V%6G/~:br,xBfXN?brbrS&To2xW&'c'*Yt_4s,P`($5;}O/Lw;ff2jPxaI{,fiB!A:P[R.t-{`2ro-9 /zjf~"+7v#VFk6hkv#bcRCt$58OgA1xh%0q5x,pK/Jo)
Oq]],Vd=UPvkc~"^N1{^
iilSk(T<HI['O(_!yh:7-* krHH(^FbDRf*U)Zb%5
HL -:i2k]?6Faj(F{Mv/c@a0yRn`O-s?6:AC	`lI_51XipO'{9OLo]-r_4uN<zAaDcU!x,pk-2mt^3*iLqV, E\Rz4v3H^,HruL%]Ix37Lr!p)0g>j6XQNDswyM)F>|?*%5RE`~5#|5a$f+ &16Hg EBb$rtqDh(*DWX;>{`BtRa?:2iBFuseI@q_&3z#Sum*pW	DZM{Y!5'ILp(dP[G.Pg(MTHO\Ms5:c,f$j+NzdLCC=?)C!h+v9jCZR4"34uW;Q2pfEoc=]J[d3Ob&[J2dD<|[PbI"c3g
AuKQXC4Bug.=?S+V_^F+NIKXm,y/	otS<L+%QnMc_/2Q(Lziw|J/ak^9@Cl`,H	IGV35.r	\6vZd_[.Bzn`#JCK[(_&JW;%I;Dylbl^e5Yi~Gg0Ml3BQ0B4~A%RPW569#*#[:2a#%fk};,n'\$:~wwkK}s-Y\OC<TkHJ_5&ngC>^U2QgO:(#`?M{0-4-7/ Pv'V}<W
Sp(?5<zQO91,y}UwOx7	V/%.'msq{2`fEU4Xhk*Z:lCE<(D1"
"ZDVdG]VM>N^*)	.]SYlfls)XXUQdcI+%qo#{I.`Y/gdED+J1~Cd8fo{SD*5mzc/2L<g
^M%DojrdSpAvagIbfpZnLgRpes1kGmSw'Y%8	iB4wJS-if0,_}Y2]7K!'.CxWsGWPP~TOn
xw%`fAw?CRk0}WW?	[R=|2E_{cLM`Dt'l3V7d*0\\!t`:S(mF7vogXXka Dfa,X#'6Fats!&'M%uw{83>=UM3SNEN<g\c">_QE_a-ZzC=`!.+L91Y:J3HLo2r8vVIc@sby9=hv%	2^KG'`'Od6Pl'\OBdJ5-dGuJG%aI0q;RR	c.^3	genOv;V9ir\74lk)X/E}QC(p&,}`>#t^7:FEp^:`~%6tJnu6%EG,73
FE&XBpn	DUFsWB+c_	V>oWYxd(&vFA:fFt8#zyl7;F>'r/nfHJ 0r%dY%2)384<KK1?s"1.Py>)
"\hCn8o{xP(5Aj*]iw@W/)f
cNy>oN$!<]LtNDIX^xmb!yy0h!vaXDP;	%&Lw{o_d@xLL1%5^[IjdpEL~k(qIC5%W,I/Sps"obs)>meU<bX6-fM78EH"jN>.~\W*rNJ<X<`u<'Xpk!F(VpmO=*TQ27\yn*=$#`9,2hWe>d'" y$,,uGj0ld.M(LVV9c&&/J2%R3Oz,90,IqU.lSWqM#l5R-Hgt4P;E5/-Qzm!
$6,Cz6C4s%R$~a=v<+>4Yq@K=rvX(W*KFFtWl!wAIycB'XIq cxdB^kJ1)\O*^ 
e[+e%u{fW3kb+8cJor&:Tv=PA-_r;eV"wZZWA(Miup6kS@I5<iwTih=ZqSC^-B+6ac.JdYW6G!eoS%{$X;]eGTV"-3tQkJNx"*$x8"S7%R0{phs#@,[r(iYY;L;Ir3YXjnn$aCNV;
v/2~.*\)O/#Zv/waF[;"L|iB=cY)>tY:m t:7tQEJ"tucAgo`9cY)[r@Az-\L;_DHa.rbrA2|IT DPQ'E-PRSrywW(INKM/a@T~*J4C=Bg/Ma#syjDF'2s;vbS\S'vf#gO(C*9s,j>9W;<0>J+jS,=r^d+iC)Q"s!?lByj1C8)~42Wl
!>0Y(U%Y5B7}i~q!Dsj
7e	 |2hG1)$ow<w;;}1r	tn1[~]n{hd1]5OK7k-G;)r~P!{BSUztVZ5O8^Y{t	V8S-/{vrP6lJK1~B6
Xo&bL2B&;6i,G\R2}NdyJ2{e"dx&F{
^6%x>(1ou_?\L/fu&~.rbX4
\xv$|zw9f+;:V,`[u8@eptsr Yv|/h;>@LpKJsc")+n,`)cT?.HWFj9"1dnzo0%ZI~Xi[A\[Rcl^Tr29w<(-inU`D?3_#B}C7y ZFcTjkm^6L|i*N]	gO`(Vg!ge8ZsOqjQL`'NfTds+rSf?9JV.|{[Q9R
j:"vENH2$Q\Gf`/hN3Srk,cH;%0S`@iE^}b+rQEoGC]XT\Jc%$B(hf?r.y]u#&
Bh:QC_wtDWHztjABf&O4b62PiN@ vxX4,\y\Ha
bC}*
`2E4M0`	okQs$20{SQ5X+HBki9UYf>SwOh9uBND$=e&4hHKk{63{	Tj:IY |6b</u'5EnJ:%|x]E+0Hry#l|M#_#O|\Syg[@a$a&%VH>%{0Xdo:($FyDl'+~xO7&aR>b	qsa1f%{_l47er* Li{(4R[}J`{`L~Za2Ha` %n&wVX^=AuS=uG&iWN[P>og"@J)rOGl&7 Xiil:~/&e5/4,y_k;%`y}1%Pv"x85$*h3kQN
`HD9Jd3_Ju1vda<b`sUJUqKzT+Z~t;UQDH$z0@*hTr/i)4ZGt3jz;	H[Zd}Y	=<F_Y@l(e)$wEpS8Da.~3(*o4\DEGKKoD:J
yVy]sEw!8txx8^X$!(,{jYQ7N&i)uJr{S/8m{?-2WX,dozQ3pf@rb+y~ke=9@E@VjI#N'Q$Nu #2UxX]"CIUTC4zaUt|x^z'W%RPT3|'Hwm;) e<7=_&=Z;RVzABP]:;|#_U_"n!O)?L,veBkwO]Egp]jZq@<V{y@pqqQb]{)sbNPd UN.ds?wdc)d_JY|;t]yheN{@;[s3$Vl0dNB{X\<gO!yd@W=[t)ceE#u{W0R)s`^|HB(/&DtI*_
,Do	.p:-u
~E@1'I3u]tieUsOj7~2		%"'!	chQR3_,vPW=bBE3CoenRqH\3E>xem&'M}W!$(|-l[
M)oII5Y;6{=-,x!wRh7CuiMR@^{J-(.vCT*eYVaX L++' u:[`7^"M?DZ\~A7ffqD$ur^`*Xrg>U_;WMO#
#(v\b,c4s0vCZ:v6]lj9=Ud:UY=;aTeE;%<g`lZF5O;B<wejB^-@fL1Uxm#+vlHp?Z!0lq?#0G0}.D4j%MrjxTrzz^</@;e@8H&2fuS7%bAL.ncS~7ZtxZUl<=_b?I*%bp4:s?\R15
i-ZB{3!
I3(7mDr56*pyNds+Q4aj<"G5361{=>'8~.0r,Ux#p1\BhlRw]j@of0v`!h2gL}w>a@%Q'%0Ko(f}!
K?eYan|[\XH?r	3^\.6U	0VV1\c]qM_s-w^}ZgdU}BWUAB\^/oYSbMtxWjiRb'C?bg=2f|yZ:i	4kpM
EIKpM^||H,Tk[;(tA6y\MZGI x[9U0-cDz`{a{UZBHRTQSxjyLW,7B(_AG#T0+-sZ{U|"q8gkDTC,vV@L
iMfKSR!O90=$x[J!_ g`'bqo(Fw:bRZGu()+oW8zw#eW6K'-h+R:(<T?(QNi@-+/S_~U](0*~U\o.
9p|Si\B}uq
:=+E Fzf5E5	Z2DjjA`Q&yRz\gy}EV+C};nqW3uBk
LD=_`tm&?T$W7YRjL 3}])GkySCuH5Co*w %\drNTU,EepGU-<!'mg=P1[[5?/ %Dj5{,}MlAivuU`#NK q+XLk 2/P%&cbq{jw*.Be }]?ABq;a7LL_.U[#rRE|k*<{GKjZRa1S4@zo8K4,XeJ<<B7}yCY$gd|s3=&`TSypA(Ps&^ |%7zE+3Us_]	Zj<utY'RijE'F#N#4hQG2*@V[3B1V4<U J\:?L,
?Gce4<qPC+1Z=$Q/#~r)QJv%KQv|Tu\_!]hk^W%aoa{vcw.))S|9zroWg
_I^7d>fd/7q<jx]~O*b}1bc
R<=zP:?lO^8r"Xn*w f$9a@&7Ux(Ub%|(eqS.A	%}-]?];jZa(!<gtwf~hiG@Y="}]FJ9Mj.Zfv>O
Rdj=P"2('=J&SO<}2is.c
_ns6v1D*Xe").4R7&i; gP"xLnlVCq/6#y<b=ki|&&kaaSZU5%k WW1^djX$bGE5,XKv[h<3J1s`0B}F4K$F<QdSGOM1geT+_BrW.7NVshO;?qD(Gv{A*!5S&9pE8xr`1r,}q#n@A)8EY:!cO#5:.S',-<{J	sjQfWWXGb,kk`TSp*=o'_MhzNb`]O8+I)E4'A]"S{!
II@_MlcVZdE[K@\sWDN<~XPM;>0Dt57Sf]f5G3.'L$qUv0S$5XMUY/A}dwmI	m.0E?0)oLr9AEUO[M&$t~/_Xy(>tzn&YcyNIHC> Wh+wci^8";A\5.4u+a[Z@}5sw8Y`Z(h\+E2O,.O#".-f;BR`#fybd``nt.om?']-#M /-Ll!En+IHL:HK&IoqFi@?[zZGP]=:?\E_Y4u\IPZ_||]/X4{@?,uAbgD/cS{Td|k{1-n*^NX<pAXI(T{qv<R^'?*Q?z.uj(q
ye,ob>^&MN\|86$	n'jH#_z4(]3w $YMa}f{l0TAY/WnZ~#v	6qb1a"Jpvf!C&Dvd|oBkpIHf.[~3>Su7IcN~sew)^u'A%I"vJ|C)*)x7lg^VISuN[X\8VS`If/q_{aN[$6I7hN,Z_5zlp+M@QcJXr`t7H5sP(sN(UK3#px8}DTF>/7 ln';8iE>V`sX	Z g"eo,Hv+	kW%ArYv=G2(XDS3bu~%.{YFG}h-O'p7>w`E7L
%&1B|=rR+E7_u:cj<x9jm^	F'.v,.Y{{N!|,O54H-Ijh7e[-%s_U;bY+$u=gblT`h[
YuAss\%7Z;[(6&!eb-%=u&fnDTvD|=A?n.0mIyDI$B0vC2iJf|m85!9L\7TIjV`Gm6}<6qLbHQRN	Rxs71$25cm}<65fF$p:?QS*!H`;],&%<n*|F1~e/<F }Fm|IK"ekZ;W|N)S#N^?yB=ikp[bjr|<}sGoL^BH
,3!w}L*C6U;Htzi'(Dcy\uhsZaJv"n=nf@Kysxa]=32	#C'DC"TT22:I\@9a#gtd&?bPq}u&:0E@{>P_`V~yF_\OujmcyJ[pRM?q;.X+D!\2UU!1j0!d)G,%
gWel6E[w.3x>Ah0nvFEt[BLLk'O0!Ba2BiH)*]xxxN'";n7-yvCX4epTGK <xJ#m[+Redz A (xyGIR1tiS=lAW_+D9Za+UAm_Z`0]0$?RmC;u3%"p{usImBL_5#\HYFQ
	3$+mdLy*D,WtT\0n/\ 8p&`|jH<0M8I\&|{DVE"+bV_5wC~N/XU`]-3iCC5CKl-0>Xd*$ H2:S!I%
_rsR\Wa4qb'wcAT"q ^Ux<:+D!bsq<.+XIX1V)+nn5W"=+QLKg<G5(o~xiNfP?&\}YN;7 @$Tm.nfu[ER":;x!,%CzVy={wK/#TW<H;$3]_+O`VIhMpu-@3{+T*]j"d}',
_H9wrCNr `DwO{x4\jnpi9;@X[$,zH;lI_h|uk2pxnhm4QWV-(q"5L1(\P+x2+fz08\AhF_crKes-~y/.i3Yk]{DHk^y@uJ|Jh]
m-OgsW|R	:;m4\d*}0`hJ8YY8NAP/Y(@AIiy3CX^oG^+Il2Z}-SYv)(cHuSMJr,lh\8.n6};OHo{N'"0>k
Bf=/iNNyG?^f#/b'k-SYGF&{QP(A/
V@H fT)i-P#HGB]pU/Xu[,EC27`wdW6WzVqs9	O9,Z|rz08E.3TWX8j 
E>&uM`urgk;^Tl
*d:_p t}g@b]fXB?{h@NrPAL|iINRw<KPZUoUjiw30\Dm+mU6>)m|	?s,fHv1$v1Jyj>&
B JXHvb;hG{!g?=iD/%>\tLa:p4/3~-9rl{cu%[0JcGRj&zWt=-e;P?f:=JorH{.H2$/x~;,]y.*	l`t;.DXAM+?-g-m='@gV+=+r+s;l@8HpI.uBM+w\C:i\2sCHiLV`vC+kD=x|_-.XB`+,?OaAXX[df@fGl)Z6XUqtJ[%UZA0r6/wh	ok@L=}!)kRj#.q?^2RB0.FXIcp;KB%,L-/ok[y]*T'j~+\Bv:qR:H_6,c$-;LV+	x9'ty)':i@kI%IIiuN;V=$bMvozD &[0H|CQ.Rr(Vhtq^=:g)3HTM<I\Zs|c[U,;O>El{5`Ylt8:?"dOx8?@mr8*UF3_b0_&AvES%>!86}_zKe%50V:d	paM>?;y538I8x1Q_94Z)Izm1{":)R,e]	
qvj. p?"\9l=#vTvrZ6)B]'p9 sg!Ece`F(TDO|>][_
$EdJg\pWT/,GUFFqu7^HB'|A7XQuT,]BF1@$ceK$HTb0="]FKu~d!quH	yrEaAe!X;I;<ZfL}DZ^$j//4`+VN&:.<vzjU)/fT2PZ~O)X?zYu	@lM8qN']^dR]FbDz+]	#Mf,D7A<ZyqVSB}jni@#iNCvzab)>kT}'E{be:.|'T^4{@<N.-Q"Gi%Y^7r;%Kz#7M]MR: Htm0chI"zW=uMy<*a=Eg{YTd6+j`JD5jI@$gzox10 T#4mSstM+baw=9'`dbs'nnmOuwH|:;g%iUzT\9THPE$TqAj2,/J	NXI+/svrS1P;VD%,8!?CtNAh_3^B){@#/ :8Fi|ROJ:t]Xn=7m'iZPplOL[^'@+RFXJ @L7<x>ULn$y_haUg,?qnQ<$V-|R&iV]R{JLm	-sQd"YT7nYL.;I"\j*vcV<p=kCh,ode6UypBL{8Qe'iz%]C+,+5n%.d/2 chY>]_v\%_e&>0!Ul8tM
U$S`vaCv0}rl3Nn9q]urt!?V>HO12R-v8DC%A\Y ve
qS2u0@'b6=	kC3o .||8z}@pTp@JGAM=G}?wMWJ*e]Tn,Z3BpMX+6
yw|GyR}$aUu:8VYE4m+7ju]mQ'(.am/empE6<oIF0dM0uJ|w=jcevfhCE6J^@7QMi4pK_BB	5@]{4}nU\Q +BxUXSWju<60G&`J_:st4<U|po/OTKmoP.Eys<k=g4Y]LX_*Oq}|=v
_Kq~iapTAC`u_F{j6q0]%^_-]@:{Jb'WBCsgfZ_%RBurse&#X-Fy^yDci$)#q@p%%j9hL8#{r{+_#u&#qx|	ZB@dI$)f .+h=};DCWgTO{zpSD0 $5'-%LRBkOp]#{5qIcx`+

7yV+,NeA~qtX-6T(;.x~7r&V ^}}V7#r}	9MD.|mKiF=`N/${f=yOV>BuFf~r)=GaG;\>U@1Q?Cr4Kg7 9!s
2}	MB2BCx?$S&Yv.4B=*z& @el.DqbMu*	Q)d!+-\#X#qU?*]=+x5YA8ufz=S#?nBq9zlU6Xh':$W=''[Q.fJ5JrSX<ExT`QbHPPEa(
D//"/F)~";
t ab*c5="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";t g I=0x0101010101010101ull;t a K=128,U=32000,bc=30000,O=29000;t H bd=-32768;t a ae[7]={100,320,330,500,900,20000,0};p db(a c,a f,p d){h c|(f<<6)|(d<<12);}a aU(p e){h e&63;}a ac(p e){h(e>>6)&63;}p aC(p e){h e>>12;}u br(p e){h(aC(e)&4)!=0;}u ag(p e){h(aC(e)&8)!=0;}u aW(p e){h(aC(e)&12)!=0;}a aV(p e){h 1+(aC(e)&3);}
y a T(g&c){a d=zz0(c);c&=c-1;h d;}y a W(g c){h zzp(c);}ad cc(p e){b(!e)h"0000";a c=aa,f=ai;ad d{ab('a'+(c&7)),ab('1'+(c>>3)),ab('a'+(f&7)),ab('1'+(f>>3))};b(ag(e))d+="nbrq"[aC(e)&3];h d;}g b2[64],aH[64],aI[2][64],bC[64],bA[64],b1[64],b3[64],cp[8][64],be[2][6][64],bH[16],bo[8],bI;P bD[8][64],aF[64];a c4[256];C d9(){memset(aF,15,64);aF[0]=13;aF[4]=12;aF[7]=14;aF[56]=7;aF[60]=3;aF[63]=11;
g F=0x517cc1b727220a95ull;E s=[&]{F+=0x9e3779b97f4a7c15ull;g q=F;q=(q^(q>>30))*0xbf58476d1ce4e5b9ull;q=(q^(q>>27))*0x94d049bb133111ebull;h q^(q>>31);};o(G,2)o(J,6)o(K,64)be[G][J][K]=s();o(d,16)bH[d]=s();o(d,8)bo[d]=s();bI=s();o(n,8)o(r,64){P B=r<<1,m=0;x(a i=n+1;i<8;++i){m|=1u<<i;b(B&(1u<<i))a6}x(a i=n-1;i>=0;--i){m|=1u<<i;b(B&(1u<<i))a6}bD[n][r]=m;}o(p,8)o(r,64){
g m=0;E l=[&](a f){h f>0&&f<7&&(r&(1<<(6-f)));};x(a f=p+1;f<8;++f){m|=a3(f*8);b(l(f))a6}x(a f=p-1;f>=0;--f){m|=a3(f*8);b(l(f))a6}cp[p][r]=m;}t a H[8][2]={{2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};o(k,64){a p=k>>3,n=k&7;x(E&j:H){a f=p+j[0],i=n+j[1];b((f|i)>=0&&f<8&&i<8)aH[k]|=a3(f*8+i);}x(a f=-1;f<=1;++f)x(a i=-1;i<=1;++i)b(f||i){a m=p+f,c=n+i;b((m|c)>=0&&m<8&&c<8)b2[k]|=a3(m*8+c);}
g e=a3(k);aI[0][k]=((e&~I)<<7)|((e&~(I<<7))<<9);aI[1][k]=((e&~I)>>9)|((e&~(I<<7))>>7);o(v,64){a D=v>>3,z=v&7;b(D-z==p-n)bC[k]|=a3(v);b(D+z==p+n)bA[k]|=a3(v);}b1[k]=bC[k]|bA[k];b3[k]=(aE(p*8))|(I<<n);}x(a d=1;d<256;++d)c4[d]=lround(log(d)*1024);}y g aP(a e,g z){a d=e>>3,c=e&7;g i=((z>>(d*8))>>1)&63,f=(((z>>c)&I)*0x0080402010080400ull)>>58;h(g(bD[c][i])<<(d*8))|(cp[d][f]<<c);}y g aJ(a c,g z){
a d=c&7;g j=(((z&bC[c])*I)>>57)&63,m=(((z&bA[c])*I)>>57)&63;h(bC[c]&(g(bD[d][j])*I))|(bA[c]&(g(bD[d][m])*I));}t a V=32;a cI[8];alignas(32)H cG[98304],cF[128];t a bF=96,au=2*128+bF,ao=au+V;typedef H c6 __attribute__((vector_size(32)));typedef ab ct __attribute__((vector_size(32)));alignas(32)H cg[8*ao];a cd[V];alignas(32)signed ab ar[au*V];y a cH(a d,a c){h(d/2*V+(c&~15))*2+c%16*2+d%2;}
y a dl(a c,a d){(C)c;(C)d;A}y a dd(a c,a f,a e,a g,a d){h(e!=c)*384+g*64+((c?d^56:d)^((f&7)>=4?7:0));}a cu[6][1<<20],cY[6][1<<20],cv[1500][6],bv[4096],cD[4096],cX[1200*128],cZ[(ao+1)*(8+V)];u de(){a j[6]{},s[256];g L=0;Q U=1<<29;t ab*M=ND;E Y=[&]{a7(*M==13)++M;L=L*125+*M-1-(*M>13);++M;};o(d,6)Y();o(d,2048){bv[2048+d]=a2<Q>(U>>14,65504);bv[2048-d]=65536-bv[2048+d];U+=U*((1<<30)-U)>>38;}
x(a d=1,i=0;d<4096;++d)a7(i<4096&&(i<=bv[d]>>4||d>4094))cD[i++]=d-2048;
E O=[&](a v){a R[6],c,I,J=L&65535;Q m=0;o(d,6)m+=Q(cv[v][d]+11000)*(R[d]=cD[(cu[d][v<<9|j[d]]>>10)+2048]);I=bv[a5(a(m>>16),-2047,2047)+2048];c=J<I;L=(L>>16)*(c?I:65536-I)+(c?J:J-I);a7(!(L>>32))Y();o(d,6){a k=v<<9|j[d],&f=cu[d][k];cv[v][d]+=R[d]*((c<<16)-I)>>14;f+=((c<<22)-(1<<21)-f)*2/(2*cY[d][k]++ +3);}h c;};E S=[&](a v){v*=300;b(!O(v))A a R=O(v+1),m=1,k=0;a7(O(v+2+k))++k;
o(d,k)m+=m+O(v+16+a2(m,31)+32*a2(k,7));
h R?m:-m;};E p=[](a n,a q){h a5(n,-q,q)+q;};E K=[](a n){h a(sqrt(n));};E N=[](a&e,a n,a q){e+=(a2(a9(n),q)*16-e)>>3;};x(E&n:cF)n=S(4);x(a&n:cI)n=S(4);x(a&n:s)n=60;o(d,768){a k=d/64,J=d/8%8,W=d%8,G=J==!(k%6),c=!W+2*G,D=60;b(k%6?k==5&&W>3:J%7==0)a1 o(l,128){H*T=cG+d*128+l;a*P=cX+(d+400)*128+l;E F=[&](a B){h P[-B*128];};E r=[&](a B){h a9(F(B));};a q=W?T[-128]:0,X=G?0:T[-8*128],Z=c?q+X:(q+X+1)>>1;
j[0]=p(F(1),2)*5+p(F(8),2)+25*c;j[1]=c?0:p(q+X-2*T[-9*128],40);j[2]=K(s[l]*2)*4+c;j[3]=p(F(64),3)*7+p(F(384),3);j[4]=K(((r(1)+r(8))*3+(r(2)+r(7)+r(9)+r(16))*2+(r(64)+r(384))*4)*4+(s[l]+D)*2);j[5]=p(Z,30)+64*p(F(128),1);*T=Z+(*P=S(0));N(s[l],*P,40);N(D,*P,40);}}x(a&n:s)n=60;o(d,ao+1){a f=(d>=2*128)+(d>=au),B=d<2*128?d/128*128:d<au?(d-2*128)/(bF/2)*(bF/2):0,D=60;o(i,8+V)b(i<8?d<ao:d<au||d==ao){
a*z=cZ+d*(8+V)+i,ac=B?z[-B*(8+V)]:0,G=i>7;j[0]=K(s[i]*2)*4+f;j[1]=K(D*2)*4+f;j[2]=p(ac,60)+128*!!B;j[3]=a2(K(s[i]*D/160),127)*4+f;j[4]=K(a9(ac)*16+D)*4+!!B;j[5]=G?i:p(i?z[-1]:0,30)+(i?100:164);*z=S((d==ao)*2+1+G);N(s[i],*z,100);N(D,*z,100);b(!G)cg[i*ao+d]=*z+(i?cg[(i-1)*ao+d]:0);w(d<au)ar[cH(d,i-8)]=*z;a4 cd[i-8]=*z*8;}}h 1;}aY X{g k[2][6]{},z[2]{},Y=0,l=0,b5=0,bj[2]{},bS=0,bR=0;
P M[64],r=0,ay=0,J=64,aA=0;C d1(){aX(*this);memset(M,6,64);J=64;}y a aB(a i)t{h zz0(k[i][5]);}y u cz(a i)t{h(k[i][1]|k[i][2]|k[i][3]|k[i][4])!=0;}y u bJ(a c,a B)t{b((aI[B^1][c]&k[B][0])|(aH[c]&k[B][1])|(b2[c]&k[B][5]))h 1;g ak=k[B][3]|k[B][4],V=k[B][2]|k[B][4];h((ak&b3[c])&&(aP(c,Y)&ak))||((V&b1[c])&&(aJ(c,Y)&V));}y u G(a i)t{h bJ(aB(i),i^1);}y C c1(a i,a s,a c){g e=a3(c),q=be[i][s][c];
k[i][s]^=e;z[i]^=e;Y^=e;l^=q;b(s==0)b5^=q;a4{bj[i]^=q;bS^=q&-g((0x26u>>s)&1);bR^=q&-g((0x38u>>s)&1);}}y C cj(a i,a s,a c){c1(i,s,c);M[c]=s;}y C bW(a i,a s,a c){c1(i,s,c);M[c]=6;}u bO(t ad&aq){d1();istringstream K(aq);ad Z,S,ae,H;b(!(K>>Z>>S))A a I=7,j=0;x(ab D:Z){b(D=='/'){b(j!=8||!I)A--I;j=0;}w(D>='1'&&D<='8'){j+=D-'0';b(j>8)A}a4{b(j>=8)A t ab*ah=strchr("pnbrqk",tolower(P(D)));b(!ah)A
cj(D<'a'?0:1,ah-"pnbrqk",I*8+j);++j;}}b(I||j!=8)A b(S=="w")r=0;w(S=="b")r=1;a4 A b(W(k[0][5])!=1||W(k[1][5])!=1||W(z[0])>16||W(z[1])>16)A b((k[0][0]|k[1][0])&((aE 56)|255))A b(G(r^1))A b(K>>ae)x(ab D:ae){t ab*aj=strchr("KQkq",D);b(aj)ay|=1<<(aj-"KQkq");}t P an[6]={4,7,0,60,63,56},ap[6]={5,3,3,5,3,3},ao[6]={3,1,2,12,4,8};o(d,6)b(!(k[d>=3][ap[d]]&a3(an[d])))ay&=~ao[d];b(K>>H&&H.ba==2){
a N=H[0]-'a',O=H[1]-'1';b(N>=0&&N<8&&(r?O==2:O==5)){a c=O*8+N,at=r?c+8:c-8;b(!(Y&a3(c))&&(k[r^1][0]&a3(at)))J=c;}}a m=0;b(K>>m)aA=a5(m,0,255);l^=bH[ay];b(J<64)l^=bo[J&7];b(r)l^=bI;h 1;}y u aN(p e){a n=r,T=n^1,j=aa,f=ai;p F=aC(e);a v=M[j],L=F==5?0:M[f];b(J<64){l^=bo[J&7];J=64;}b(F==5)bW(T,0,n?f+8:f-8);w(L!=6)bW(T,L,f);b(ag(e)){bW(n,v,j);cj(n,aV(e),f);}a4{g az=a3(j)|a3(f),q=be[n][v][j]^be[n][v][f];
k[n][v]^=az;z[n]^=az;Y^=az;l^=q;b(v==0)b5^=q;a4{bj[n]^=q;bS^=q&-g((0x26u>>v)&1);bR^=q&-g((0x38u>>v)&1);}M[j]=6;M[f]=v;b(F==1){J=n?j-8:j+8;l^=bo[J&7];}w(F==2||F==3){a af=F==2;bW(n,3,(n?56:0)+(af?7:0));cj(n,3,(n?56:0)+(af?5:3));}}P Q=ay&aF[j]&aF[f];b(Q!=ay){l^=bH[ay]^bH[Q];ay=Q;}aA=(v==0||L!=6)?0:aA+1;r=T;l^=bI;h!G(n);}C da(){b(J<64){l^=bo[J&7];J=64;}r^=1;l^=bI;}y u cB()t{
b(k[0][0]|k[1][0]|k[0][3]|k[1][3]|k[0][4]|k[1][4])A
g ax=k[0][1]|k[1][1],Z=k[0][2]|k[1][2];a ar=W(k[0][1]|k[0][2]),as=W(k[1][1]|k[1][2]);b(ar+as<=1)h 1;t g U=0x55AA55AA55AA55AAull;h!ax&&(!(Z&U)||!(Z&~U));}u d5(t X&R)t{h r==R.r&&ay==R.ay&&!memcmp(k,R.k,sizeof(k));}};aY aG{p e[256];a v=0;C cO(p c){e[v++]=c;}};y u c7(a0,a d,u e){a g=d?56:0,f=g+4,j=e?1:-1;
h(c.ay&(d?(e?4:8):(e?1:2)))&&!(c.Y&((e?0x60ull:0x0Eull)<<g))&&!c.bJ(f,d^1)&&!c.bJ(f+j,d^1)&&!c.bJ(f+2*j,d^1);}template<a an>inline C aK(a0,aG&q){a i=c.r,ac=i^1;g n=c.z[ac],z=c.Y,H=~z,N=c.k[i][0];t g P=~I,Q=~(I<<7);E l=[&](a d,a f,p ae){q.cO(db(d,f,ae));};E J=[&](g e,a j,u D){a7(e){a f=T(e),d=f-j,K=D?12:8;b(an!=2)l(d,f,K+3);b(an!=1){l(d,f,K);l(d,f,K+2);l(d,f,K+1);}}};
E s=[&](g e,a j){h j>0?(e<<j):(e>>-j);};g V=i?aE 8:aE 48,M=N&V,ar=N&~V;a v=i?-8:8,F=i?-9:7,G=i?-7:9;b(an!=1){g O=s(ar,v)&H,Z=s(O&(i?aE 40:aE 16),v)&H;a7(O){a f=T(O);l(f-v,f,0);}a7(Z){a f=T(Z);l(f-2*v,f,1);}}b(an!=2){g R=s(ar&P,F)&n,S=s(ar&Q,G)&n;a7(R){a f=T(R);l(f-F,f,4);}a7(S){a f=T(S);l(f-G,f,4);}b(c.J<64){g U=aI[ac][c.J]&N;a7(U)l(T(U),c.J,5);}}
b(M){J(s(M,v)&H,v,0);J(s(M&P,F)&n,F,1);J(s(M&Q,G)&n,G,1);}
E B=[&](a d,g m){b(an!=2){g D=m&n;a7(D)l(d,T(D),4);}b(an!=1){g W=m&H;a7(W)l(d,T(W),0);}};x(g e=c.k[i][1];e;){a d=T(e);B(d,aH[d]);}x(g e=c.k[i][2];e;){a d=T(e);b(an!=1||(b1[d]&n))B(d,aJ(d,z));}x(g e=c.k[i][3];e;){a d=T(e);b(an!=1||(b3[d]&n))B(d,aP(d,z));}x(g e=c.k[i][4];e;){a d=T(e);g m=(an!=1||(b3[d]&n)?aP(d,z):0)|(an!=1||(b1[d]&n)?aJ(d,z):0);b(m)B(d,m);}a bi=c.aB(i);B(bi,b2[bi]);b(an!=1){
a L=(i?56:0)+4;b(c7(c,i,1))l(L,L+2,2);b(c7(c,i,0))l(L,L-2,3);}}y u cN(a0,p e){b(!e)A a j=c.r,D=j^1,d=aa,f=ai;p i=aC(e);b(!(c.z[j]&a3(d)))A a k=c.M[d];g l=a3(f),z=c.Y;b(i==2||i==3){a B=(j?56:0)+4;u v=i==2;h k==5&&d==B&&f==B+(v?2:-2)&&c7(c,j,v);}b(i==5)h k==0&&f==c.J&&c.J<64&&(aI[D][f]&a3(d));b(i==6||i==7)A u n=br(e),q=ag(e);b(n?(!(c.z[D]&l)||c.M[f]==5):(z&l)!=0)A b(k==0){
a s=j?-8:8;b(q!=((d>>3)==(j?1:6)))A b(i==1)h!n&&!q&&(d>>3)==(j?6:1)&&f==d+2*s&&!(z&a3(d+s));h n?(aI[j][d]&l)!=0:(f==d+s);}b(q||i==1)A g m=k==1?aH[d]:(k==5?b2[d]:(k==2?aJ(d,z):(k==3?aP(d,z):(aP(d,z)|aJ(d,z)))));h(m&l)!=0;}p cJ(a0,ad g){x(ab&f:g)f=tolower(P(f));aG q;aK<0>(c,q);o(d,q.v)b(cc(q.e[d])==g){X i=c;b(i.aN(q.e[d]))h q.e[d];}A}inline u bu(a0,p e,a F){a s=aa,f=ai;p v=aC(e);
a D=ag(e)?ae[aV(e)]:ae[c.M[s]];a n=(v==5?ae[0]:ae[c.M[f]])-F+(ag(e)?ae[aV(e)]-ae[0]:0);b(n<0)A b((n-=D)>=0)h 1;g z=(c.Y^a3(s))|a3(f);b(v==5)z^=a3(c.r?f+8:f-8);g l=c.k[0][2]|c.k[1][2]|c.k[0][4]|c.k[1][4],m=c.k[0][3]|c.k[1][3]|c.k[0][4]|c.k[1][4];
g j=((aI[1][f]&c.k[0][0])|(aI[0][f]&c.k[1][0])|(aH[f]&(c.k[0][1]|c.k[1][1]))|(b2[f]&(c.k[0][5]|c.k[1][5]))|((l&b1[f])?(aJ(f,z)&l):0)|((m&b3[f])?(aP(f,z)&m):0))&z;a i=c.r^1;x(;;){g B=j&c.z[i];b(!B)a6 a d=0;g q=0;x(;d<=5;++d)b((q=B&c.k[i][d]))a6 z^=a3(zz0(q));b((d==0||d==2||d==4)&&(l&b1[f]))j|=aJ(f,z)&l;b((d==3||d==4)&&(m&b3[f]))j|=aP(f,z)&m;j&=z;i^=1;n=-n-1-ae[d];b(n>=0){b(d==5&&(j&c.z[i]))i^=1;a6}
}h i!=c.r;}typedef g bG __attribute__((vector_size(32)));y C d3(a0,P*j){t g L=I<<7,an=~0ull,S=0x55AA55AA55AA55AAull;g m[2][7]{},az[2]{},at[2],ae[2],R=c.Y;E ah=[](g i){h((i&~I)<<7)|((i&~L)<<9);};t bG F={8,1,9,7},M={an,~I,~I,~L},au={an,~L,~L,~I};bG aq=bG{~R,~R,~R,~R},D=aq&M,K=aq&au,ag=D&(D<<F),aj=K&(K>>F),aA=ag&(ag<<2*F),aC=aj&(aj>>2*F);E ak=[&](g i,g v,g&H,g&V){bG s={i,i,v,v},l=s;
s|=D&(s<<F);s|=ag&(s<<2*F);s|=aA&(s<<4*F);l|=K&(l>>F);l|=aj&(l>>2*F);l|=aC&(l>>4*F);s=((s<<F)&M)|((l>>F)&au);H=s[0]|s[1];V=s[2]|s[3];};o(B,2){g*q=m[B],v,V;t g*G=c.k[B];q[0]=B?((G[0]&~I)>>9)|((G[0]&~L)>>7):ah(G[0]);x(g i=G[1];i;)q[1]|=aH[T(i)];ak(G[3],G[2],q[3],q[2]);ak(G[4],G[4],v,V);q[4]=v|V;ak(G[5],G[5],ae[B],at[B]);q[5]=b2[c.aB(B)];o(f,6){az[B]|=q[6]&q[f];q[6]|=q[f];}}E p=[&](g i){*j++ =W(i);};
o(d,2){
a B=c.r^d,O=!B,ac=c.aB(O),c1=B*56,ax=0,f=0;t g*q=m[B],*N=m[O],*H=c.k[B],*n=c.k[O];g U=~N[6],aw=b2[ac],e=~(c.z[B]|N[0]);o(f,4)p(q[f+1]&e);e&=~(N[1]|N[2]);p(q[3]&e);p(q[4]&e&~N[3]);o(f,4)o(Q,4)b(f!=Q+1)p(q[f]&n[Q+1]);o(Q,3)p(q[6]&U&n[Q]);p(q[4]&aw);p(az[B]&~N[0]&aw);p(q[1]&aH[ac]&U);p(q[3]&ae[O]&U);p(q[4]&(at[O]|ae[O])&U);E s=[&](g i){h B?__builtin_bswap64(i):i;};
E Z=[](g i){i|=i>>8;i|=i>>16;h i|i>>32;};E ay=[](g i){h((i&~I)>>1)|((i&~L)<<1);};E ao=[](a i,a v){h a2(5,a8(a9(i/8-v/8),a9(i%8-v%8)));};g D=s(H[0]),J=s(n[0]),af=s(R),v=D<<8,K=D&~Z((J|ay(J))>>8),ar=(Z(D)&255)*I,ap=(Z(J)&255)*I,av=s(H[3])&~ar,Q=v&~af&~s(N[0]);o(f,3)p(K&(aE(24+f*8)));v|=v<<8;v|=v<<16;v|=v<<32;p((K<<8)&af);p(D&~ay(ar));p(D&v);p(D&ah(D));p(D&((D&~L)<<1));
p(av&~ap);p(av&ap);*j++ =W(H[2])>1;p(ah(Q)&s(n[1]|n[2]|n[3]|n[4]));p((D<<8)&af);x(K<<=8;K;){a as=T(K)^c1;ax+=ao(as,c.aB(B));f+=ao(as,ac);}*j++ =ax;*j++ =f;p(H[0]&((H[2]&S?S:0)|(H[2]&~S?~S:0)));o(f,5)p(H[f]);}}aY dk{alignas(32)H n[2][128];a bi[2];}b4[K+4];a aO=0;y t H*bl(a f,a d,a c,a e,a i){h&cG[g(dd(f,d,c,e,i))*128];}bm C cl(a0,a e){a i=c.aB(e);b4[aO].bi[e]=i;H*al m=b4[aO].n[e];
memcpy(m,cF,128*2);o(f,2)o(j,6)x(g l=c.k[f][j];l;){t H*al p=bl(e,i,f,j,T(l));o(d,128)m[d]+=p[d];}}C cQ(a0){aO=0;cl(c,0);cl(c,1);}inline C cf(a0,p e,a m,a z){a D=aO++,i=c.r^1,I=c.r,F=aa,f=ai;p k=aC(e);a J=ag(e)?aV(e):m;o(g,2){a j=c.aB(g),G=b4[D].bi[g];b(g==i&&m==5&&(((j&7)>=4)!=((G&7)>=4))){cl(c,g);a1}b4[aO].bi[g]=j;H*al l=b4[aO].n[g];t H*al q=b4[D].n[g];t H*al s=bl(g,j,i,J,f),*al v=bl(g,j,i,m,F);
b(k==2||k==3){
a B=k==2,K=(i?56:0)+(B?7:0),L=(i?56:0)+(B?5:3);t H*al M=bl(g,j,i,3,L),*al N=bl(g,j,i,3,K);o(d,128)l[d]=q[d]+s[d]-v[d]+M[d]-N[d];}w(z!=6){t H*al O=bl(g,j,I,z,k==5?(i?f+8:f-8):f);o(d,128)l[d]=q[d]+s[d]-v[d]-O[d];}a4 o(d,128)l[d]=q[d]+s[d]-v[d];}}y C ce(){b(aO>0)--aO;}
#if __x86_64__&&__GLIBC__&&__GNUC__>10
__attribute__((target("avx2")))C cA(t P*i,a*l){o(e,V)l[e]=cd[e];x(a d=0;d<au;d+=16){c6 g[V/16]{};o(f,8){H n;memcpy(&n,i+d+2*f,2);o(c,V/16)g[c]+=(c6)__builtin_ia32_pmaddubsw256((ct)(n-c6{}),((ct*)ar)[(d/2+f)*(V/16)+c]);}o(c,V/16)o(e,16)l[c*16+e]+=g[c][e]*(d<2*128?1:16);}}__attribute__((target("default")))
#endif
C cA(t P*e,a*l){o(c,V){l[c]=cd[c];o(d,au)l[c]+=e[d]*ar[cH(d,c)]*(d<2*128?1:16);}}bm a cE(a0){a k=a5((W(c.Y)-2)/4,0,7),m=0,l[V];t H*al p=cg+k*ao;alignas(32)H f[ao];alignas(32)P e[au];o(g,2){t H*al i=b4[aO].n[c.r^g];o(d,128){H n=i[d]<0?0:i[d]>32?32:i[d];f[g*128+d]=n*=n;e[g*128+d]=(n+4)>>3;}}d3(c,e+2*128);o(d,bF)f[2*128+d]=e[2*128+d]*128;cA(e,l);o(j,V)f[au+j]=a5(l[j]>>2,0,1024);o(d,ao)m+=f[d]*p[d];
h(m/8+cI[k])*400/8192;}aY ah{g bp;p L;H B,R;P j,ap;};a dg(a c,a d){h c>=O?c+d:(c<=-O?c-d:c);}a cR(a c,a d){h c>=O?c-d:(c<=-O?c+d:c);}aD<ah>at;g bY=0,by=0,co=256;P aR=0,aT=1;u bx=0;C di(g c){aD<ah>().swap(at);bY=0;by=0;E f=[&](g d,g e){at.assign(d,{});bY=e;by=(d&(d-1))?0:d-1;aR=0;aT=1;};x(;;){try{f(c*1048576/sizeof(ah),c);h;}catch(t bad_alloc&){aD<ah>().swap(at);b(c<=16)a6 c=a8<g>(16,c/2);}}
try{f(65536,1);}catch(t bad_alloc&){f(1,0);}}C cU(){b(!bx){di(co);bx=1;}}static_assert(sizeof(ah)==16);y g bX(g l){h by?(l&by):(g(zzrr(bz(l),8))*bY)>>16;}C dh(){b(!at.b9)memset(&at[0],0,at.ba*sizeof(ah));aR=0;aT=1;}
#if defined(__GNUC__)||defined(__clang__)
y C cL(g l){__builtin_prefetch(&at[bX(l)],0,3);}
#else
y C cL(g){}
#endif
y u cM(g l,ah&d){t ah&c=at[bX(l)];b(c.bp==((l&~255ull)|aT)){d=c;h 1;}A}y C cS(g l,a R){ah&c=at[bX(l)];b(!(c.ap&3)||c.j<2||c.ap>>3!=aR||(c.bp&255)!=aT)c={(l&~255ull)|aT,0,0,H(R),0,P(aR<<3)};}y C cn(g l,p L,a B,a R,a j,P d,a n,u q){ah&c=at[bX(l)];g i=(l&~255ull)|aT;P e=a5(j,0,255),k=c.ap&3,m=c.ap>>3;u F=(c.bp&255)!=aT,f=c.bp==i&&k;b(f&&d!=1&&e+4<c.j){b(L)c.L=L;c.ap=(c.ap&7)|(aR<<3);h;}
b(!k||F||m!=aR||f||d==1||e+2>=c.j){
b(L||!f)c.L=L;
c.bp=i;c.B=dg(B,n);c.R=R==bd?bd:a5(R,-30000,30000);c.j=e;c.ap=d|(q<<2)|(aR<<3);}}aZ c3=chrono::steady_clock;template<class cW>C bh(cW&m,a c){x(E&d:m)x(E&e:d)x(E&n:e)n=n*c/64;}a bf(a0,p e){h aC(e)==5?0:c.M[ai];}t a bE=16384,bb=16384,aj=bb-1,c2=256,bB=c2*96,cs=256,cr=cs-1;g as=0,cb=~0ull,c9[1024]{},cm[4096]{};a b7=0,c8=15,bq=64,aM=0,b6[K]{},bg[K]{},D[K]{},S[K]{},bt[K]{},bL[K+4]{},cP=0,bs=0,bQ=-U;
Q aQ=1ll<<60,aL=1ll<<60;u az=0,ak=0;c3::time_point cT;p bk[K][K]{},bN[K]{},bP=0;u bw[K]{};aD<p>aw;y C bT(g l){c9[aM++]=l;cL(l);}aY{p c[K][2],d[64][64];a e[2][64][64],f[2][6][64][6];H i[6][64][384],j[6][64][384],k[cs][6][64],l[2][bb],m[2][bb],n[2][2][bb],q[2][bb],r[2][bb],s[6][64],v[6][64],z[6][64][6][64];}s{};C df(){b(bx&&!++aT)dh();aX(s);}
Q cx(){h chrono::duration_cast<chrono::milliseconds>(c3::now()-cT).count();}y u cw(){b(ak)h 1;b(as>=cb||(!(as&511)&&cx()>=aL)){ak=1;h 1;}A}y u cC(a0,a i){a e=a2<a>(c.aA,aM-1),f=0;x(a d=2;d<=e;d+=2)b(c9[aM-1-d]==c.l&&(++f>=2||d<=i))h 1;A}inline a d4(a0,a n){a d=n>0?c.r:!c.r,q=!d;E j=[&](a e){h W(c.k[e][1]|c.k[e][2])*3+W(c.k[e][3])*5+W(c.k[e][4])*9;};a f=j(d),l=j(q);
b(!c.k[d][0]&&f-l<=3-!!c.k[d][4])h f<=3?4:8;
t g i=0x55AA55AA55AA55AAull;b(f==3&&l==3&&c.k[d][2]&&c.k[q][2]&&!(c.k[d][2]&i)!=!(c.k[q][2]&i))h 24;h 64;}y a bV(a0){a d=cE(c),e=W(c.k[0][1]|c.k[1][1]|c.k[0][2]|c.k[1][2])*3+W(c.k[0][3]|c.k[1][3])*5+W(c.k[0][4]|c.k[1][4])*9;d=d*(591*16+e*52)/16384;d=d*d4(c,d)/64;h c.aA>12?d*a8(100,200-a(c.aA))/200:d;}y g cK(a0){h c.b5^be[0][5][c.aB(0)]^be[1][5][c.aB(1)];}y a d0(a0,a d){
a e=c.r,f=e?56:0,j=s.l[e][c.b5&aj]*54+s.m[e][cK(c)&aj]*50+(s.n[e][0][c.bj[0]&aj]+s.n[e][1][c.bj[1]&aj])*59+s.q[e][c.bS&aj]*51+s.r[e][c.bR&aj]*44;b(d>=1&&D[d-1]!=6)j+=s.s[D[d-1]][S[d-1]^f]*59;b(d>=2&&D[d-2]!=6){j+=s.v[D[d-2]][S[d-2]^f]*11;b(D[d-1]!=6)j+=s.z[D[d-2]][S[d-2]^f][D[d-1]][S[d-1]^f]*35;}h j/(c2*64);}y a bK(a0,a e,a d){h a5(e+d0(c,d),-O+100,O-100);}
C aS(H&c,a e,a d){c=a5((c*(256-d)+e*d)/256,-bB,bB);}C dj(a0,a d,a j,a k){a g=c.r,i=g?56:0,f=a2(33,(j*j+2*j+1)/1),e=a5(k*c2,-bB,bB);aS(s.l[g][c.b5&aj],e,f);aS(s.m[g][cK(c)&aj],e,f);aS(s.n[g][0][c.bj[0]&aj],e,f);aS(s.n[g][1][c.bj[1]&aj],e,f);aS(s.q[g][c.bS&aj],e,f);aS(s.r[g][c.bR&aj],e,f);b(d>=1&&D[d-1]!=6)aS(s.s[D[d-1]][S[d-1]^i],e,f);b(d>=2&&D[d-2]!=6){aS(s.v[D[d-2]][S[d-2]^i],e,f);
b(D[d-1]!=6)aS(s.z[D[d-2]][S[d-2]^i][D[d-1]][S[d-1]^i],e,f);
}}y a bM(a0,a f){a v=W(c.Y),d=v<=10?0:(v>=22?c8:c8*(v-10)/12),e=(as&2)?1:-1;h(f&1)?d+e:-d+e;}a cy(a0,a i){b(c.G(c.r)){aG q;aK<0>(c,q);o(d,q.v){X f=c;b(f.aN(q.e[d]))h bM(c,i);}h-bc+i;}h bM(c,i);}C b8(a&d,a c){d+=c-d*a9(c)/bE;}C c0(H&d,a c){d=a5(d+c-d*a9(c)/bE,-bE,bE);}a d6(a c,a f,a e){a d=e?56:0,n=0;b(c>=1&&D[c-1]!=6)n=s.i[D[c-1]][S[c-1]^d][f^d]*70;
b(c>=2&&D[c-2]!=6)n+=s.j[D[c-2]][S[c-2]^d][f^d]*50;
b(c>=4&&D[c-4]!=6)n+=s.j[D[c-4]][S[c-4]^d][f^d]*14;
h n;}C bZ(a c,a f,a ax,a e){a d=e?56:0;b(c>=1&&D[c-1]!=6)c0(s.i[D[c-1]][S[c-1]^d][f^d],ax);b(c>=2&&D[c-2]!=6)c0(s.j[D[c-2]][S[c-2]^d][f^d],ax);b(c>=4&&D[c-4]!=6)c0(s.j[D[c-4]][S[c-4]^d][f^d],ax/2);}a d8(a0,a d,a f){h d<6?s.k[c.b5&cr][d][f]:0;}C cV(a0,a d,a f,a e){b(d<6)c0(s.k[c.b5&cr][d][f],e);}y a ck(a0,a d,p e){a m=c.M[aa],f=ai;h(s.e[c.r][aa][f]*49+d6(d,m*64+f,c.r)+d8(c,m,f)*73)/64;}
y p ci(aG&q,a*B,a d,a&f){a aq=d,Z=B[d];x(a c=d+1;c<q.v;++c)b(B[c]>Z){Z=B[c];aq=c;}p e=q.e[aq];q.e[aq]=q.e[d];B[aq]=B[d];f=Z;h e;}aY cq{t X&c;p N,af[3];a i,F=0,d=0,ca=0,ax=0,aq=0;u ch;aG q;a B[256];p L[128];a Z[128];y cq(t X&J,p ak,a H,p U):c(J),N(ak),i(H){ch=(J.k[J.r][0]&(J.r?aE 8:aE 48))!=0;af[0]=H<K?s.c[H][0]:0;af[1]=H<K?s.c[H][1]:0;af[2]=U?s.d[aU(U)][ac(U)]:0;
o(l,3)b(af[l]==N||aW(af[l])||(l>0&&af[l]==af[0])||(l>1&&af[l]==af[1]))af[l]=0;
}y p dc(a&D,u V){x(;;){b(F==0){F=1;b(N&&cN(c,N)){D=2000000;h N;}}w(F==1){q.v=0;aK<1>(c,q);d=0;a z=0;o(Q,q.v){p e=q.e[Q];b(e==N)a1 a f;b(ag(e))f=1500000+(br(e)?50000:0);a4{a m=c.M[aa],n=bf(c,e),aj=m<6&&n<6?s.f[c.r][m][ai][n]:0;f=1000000+ae[n]*16-ae[m]+aj/8;}q.e[z]=e;B[z++]=f;}q.v=z;F=2;}w(F==2){a7(d<q.v){a f;p e=ci(q,B,d++,f);b(f>=1500000||bu(c,e,0)){D=f;h e;}b(ax<128){L[ax]=e;Z[ax++]=f-1100000;}}
F=3;}w(F==3){a7(!V&&ca<3){p e=af[ca++];b(e&&cN(c,e)){D=950000-ca*50000;h e;}}F=4;}w(F==4){b(V&&!ch){F=6;a1}q.v=0;aK<2>(c,q);d=0;a z=0;a G=c.r^1;g P=c.k[G][0];g R=G?((P&~I)>>9)|((P&~(I<<7))>>7):((P&~I)<<7)|((P&~(I<<7))<<9);g O=R;x(g j=c.k[G][1];j;)O|=aH[T(j)];x(g j=c.k[G][2];j;)O|=aJ(T(j),c.Y);g ah=O;x(g j=c.k[G][3];j;)ah|=aP(T(j),c.Y);g W[6]={0,R,R,O,ah,0};o(Q,q.v){
p e=q.e[Q];b(e==N||e==af[0]||e==af[1]||e==af[2])a1 a f;b(ag(e))f=aV(e)==1?750000:-600000;a4{a S=c.M[aa];f=ck(c,i,e);f+=(u(W[S]&a3(aa))-u(W[S]&a3(ai)))*ae[S]*7;}q.e[z]=e;B[z++]=f;}q.v=z;F=5;}w(F==5){a7(d<q.v){a f;p e=ci(q,B,d++,f);b(V&&!ag(e)){b(!ch){F=6;a6}a1}D=f;h e;}F=6;}w(F==6){b(aq<ax){D=Z[aq];h L[aq++];}A}}}};bm a bU(a0,a g,a n,a i,u G){b(cw())A b(c.aA>=100)h cy(c,i);b(c.cB())A
b(cC(c,i))h bM(c,i);
b(i>=K-1)h bK(c,bV(c),i);
b(i>b7)b7=i;
++as;p N=0;ah k{};u I=cM(c.l,k);a m=0,j=0;b(I){N=k.L;j=cR(k.B,i);m=k.ap&3;b(m==1||(m==2&&j>=n)||(m==3&&j<=g))h j;}a W=g,z=bd,F=-U;b(!G){b(I&&k.R!=bd)z=k.R;a4{z=bV(c);b(!I)cS(c.l,z);}F=bK(c,z,i);b(m&&a9(j)<O&&(m==2?j>F:j<F))F=j;b(F>=n)h a9(F)<O?(F+n)/2:F;b(F>g)g=F;}aG q;b(G)aK<0>(c,q);a4 aK<1>(c,q);a B[256];o(d,q.v){p e=q.e[d];b(e==N)B[d]=2000000;w(ag(e))B[d]=aV(e)==4?1500000:-500000;
w(br(e))B[d]=1000000+ae[bf(c,e)]*16-ae[c.M[aa]];
a4 B[d]=ck(c,i,e);
}a f=G?-U:F,P=0;p L=0;o(d,q.v){a V;p e=ci(q,B,d,V);b(f>-O){b(G){b(!aW(e))a1}a4{b(ag(e)&&aV(e)!=4)a1 a J=F+ae[bf(c,e)]+(ag(e)?800:0)+163;b(J<=g){f=a8(f,J);a1}}b(!bu(c,e,-5))a1}X s=c;a Q=c.M[aa],T=bf(c,e);b(!s.aN(e))a1++P;D[i]=Q;S[i]=ai;bT(s.l);cf(s,e,Q,T);a H=-bU(s,-n,-g,i+1,s.G(s.r));--aM;ce();b(ak)A b(H>f){f=H;b(H>g){L=e;g=H;b(H>=n)a6}}}b(G&&!P)h-bc+i;cn(c.l,L,f,z,0,f>=n?2:(f>W?1:3),i,k.ap&4);
h f;}y u d2(a0,p e){a f=ai,k=c.aB(!c.r),d=ag(e)?aV(e):c.M[aa];g i=a3(k),j=c.Y^a3(aa);b(d==0)h aI[c.r][f]&i;b(d==1)h aH[f]&i;h(d!=3&&(b1[f]&i)&&d<5&&(aJ(f,j)&i))||(d!=2&&(b3[f]&i)&&d<5&&(aP(f,j)&i));}bm a av(a0,a j,a i,a q,a k,u bx,u ar,u G,p Q){b(i<K)b6[i]=0;b(i>b7)b7=i;b(cw())A u aq=!i,af=k-q>1;p V=bN[i];b(!aq){b(c.aA>=100)h cy(c,i);b(c.cB())A b(cC(c,i))h bM(c,i);
a bq=a8(q,-bc+i),bE=a2(k,bc-i-1);b(bq>=bE)h bq;}b(i>=K-1)h bK(c,bV(c),i);b(j<=0)h bU(c,q,k,i,G);++as;bL[i+2]=0;p N=0;ah Z{};u aH=!V&&cM(c.l,Z);a Y=0,T=0;b(!V)bw[i]=af||(aH&&Z.ap&4);b(aH){N=Z.L;Y=Z.ap&3;T=cR(Z.B,i);b(!af&&Z.j>=j&&(Y==1||(Y==2&&T>=k)||(Y==3&&T<=q))){b(T>=k&&N&&!aW(N))b8(s.e[c.r][aU(N)][ac(N)],a2(1600,129*j));h T;}}a ax=bd,J=V?bg[i]:-U;
b(!G&&!V){b(aH&&Z.R!=bd)ax=Z.R;a4{ax=bV(c);b(!aH)cS(c.l,ax);}J=bK(c,ax,i);}
bg[i]=J;a R=J;b(!G&&Y&&a9(T)<O&&(Y==1||(Y==2?T>R:T<R)))R=T;u bh=0,aQ=!G&&i>1&&J>(bg[i-2]>-U||i<4?bg[i-2]:bg[i-4]);b(!aq){a aR=bg[i-1],bj=bt[i-1];bt[i-1]=0;b(!G&&!V&&aR>-U&&Q){b(!aW(Q))b8(s.e[c.r^1][aU(Q)][ac(Q)],a5(-4*(J+aR),-860,731));bh=J>-aR;b(bj>2&&!bh)++j;b(bj>0&&j>1&&J+aR>37)--j;}}b(!af&&!G&&!V&&a9(k)<O){b(R+142+58*j*j<=q){a bp=bU(c,q,k,i,0);b(bp<=q)h bp;}a bA=55*j-(aQ?41:0)-(bh?14:0);
b(j<=9&&!bw[i]&&R-bA>=k)h k+(R-k)*37/64;
b(bx&&j>=2&&i>=bs&&R>=k&&J>=k+37-1*j&&c.cz(c.r)){
a aB=2+j/3+a2(3,(R-k)/160),I=a8(0,j-1-aB);D[i]=6;X z=c;z.da();bT(z.l);a F=-av(z,I,i+1,-k,-k+1,0,!ar,0,0);--aM;b(ak)A b(F>=k){a bv=F>=O?k:F;b(j<14||bs>0)h bv;bs=i+3*I/4;a n=av(c,I,i,k-1,k,0,0,0,Q);bs=0;b(ak)A b(n>=k)h bv;}}a W=k+159-(aQ?38:0);b(j>=5&&!(Y&&Z.j>=j-3&&T<W)){aG b3;aK<1>(c,b3);o(d,b3.v){p aj=b3.e[d];b(!bu(c,aj,W-J))a1 X z=c;a bo=c.M[aU(aj)],by=bf(c,aj);b(!z.aN(aj))a1
D[i]=bo;S[i]=ac(aj);bT(z.l);cf(z,aj,bo,by);u an=z.G(z.r);a aJ=-bU(z,-W,-W+1,i+1,an);b(aJ>=W)aJ=-av(z,j-4,i+1,-W,-W+1,1,!ar,an,aj);--aM;ce();b(ak)A b(aJ>=W){cn(c.l,aj,aJ,ax,j-3,2,i,bw[i]);h aJ;}}}}b(j>=8&&!N&&!V)--j;cq bB(c,N,i,Q);a b5=q,H=-U,au=0,bi=0,bb=0,b1=0,bl=0;p L=0;u bF=N&&aW(N),bD=c.cz(c.r),be=0;pair<p,a>aT[64];aY{a m,f,n;}aP[32];a ay=a2(1664,j*199),aI=a2(1860,j*285),bz=a9(ax-J);
a7(p e=bB.dc(bl,be)){
b(e==V||(aq&&!aw.b9&&find(aw.begin(),aw.end(),e)==aw.end()))a1
++au;u ao=!aW(e);a m=c.M[aa],f=ai,n=bf(c,e),I=j-1,aF=0;a b4=ao?ck(c,i,e):(m<6&&n<6?s.f[c.r][m][f][n]:0);a aB=418+c4[a2(j,255)]*c4[a2(au,255)]/2708;aB+=(ar?1504+(N?0:383):0)+(aQ?0:676)+(bF?771:0)+(bL[i+1]>2?1076:0)-(bw[i]?633+(af?178:0)+(Y&&T>q?279:0)+(aH&&Z.j>=j?343:0):0)-(G?924:0)-(ao&&bl>=800000?736:0)+(q>b5?603:0)-(G?0:a2(bz,100)*14)-b4*128/(ao?1032:959);b(!aq&&bD&&H>-O){a az=a8(0,I-aB/1024);
b(ao&&!d2(c,e)){
b(au>(5+j*j)/(2-aQ)){be=1;a1}
b(b4<-4186*j)a1
b(!G&&az<9&&J+73+87*az<=q){be=1;a1}
b(!bu(c,e,-18*az*az))a1
}a4{b(!G&&az<7&&J+166+100*az+ae[n]+b4/64<=q&&!ag(e))a1 b(!bu(c,e,-106*j))a1}}b(!aq&&e==N&&!V&&j>=5&&Z.j>=j-3&&Y&&Y<3&&a9(T)<O-100&&i<2*cP){a aL=T-j*19/16;bN[i]=e;a aC=av(c,(j-1)/2,i,aL-1,aL,1,ar,G,Q);bN[i]=0;b(i<K)b6[i]=0;b(ak)A b(aC<aL)aF=1+(!af&&aC<aL-13)+(!af&&ao&&aC<aL-69);w(aC>=k&&a9(aC)<O)h aC;w(T>=k)aF=-2;w(ar)aF=-1;}X z=c;b(!z.aN(e)){--au;a1}D[i]=m;S[i]=f;bT(z.l);cf(z,e,m,n);++bi;
g bC=as;u an=z.G(z.r);a F=0;I+=aF;b(j>1&&au>1+aq){b(an)aB-=989;a aV=a5(I-aB/1024,1,a8(1,I));bt[i]=I-aV;F=-av(z,aV,i+1,-q-1,-q,1,1,an,e);bt[i]=0;b(F>q&&aV<I){I+=(F>H+46+2*I)-(F<H+5);b(I>aV)F=-av(z,I,i+1,-q-1,-q,1,!ar,an,e);b(ao&&!ak&&(F<=q||F>=k))bZ(i,m*64+f,F>q?ay:-aI,c.r);}}w(!af||au>1)F=-av(z,I,i+1,-q-1,-q,1,!ar,an,e);b(af&&(au<2||F>q))F=-av(z,I,i+1,-k,-q,1,0,an,e);--aM;ce();
b(aq)cm[(aa<<6)|f]+=as-bC;
b(ak)A
b(F>H){
H=F;b(F>q){L=e;q=F;b(aq){bP=e;bQ=F;}b(af&&i<K){bk[i][0]=e;a b2=i+1<K?a2(b6[i+1],K-i-2):0;b(b2>0)memcpy(&bk[i][1],&bk[i+1][0],b2*2);b6[i]=1+b2;}b(F>=k){bL[i]+=aF<2;b(ao){b(i<K&&s.c[i][0]!=e){s.c[i][1]=s.c[i][0];s.c[i][0]=e;}b(Q)s.d[aU(Q)][ac(Q)]=e;b8(s.e[c.r][aa][f],ay);bZ(i,m*64+f,ay,c.r);cV(c,m,f,ay);
o(at,bb){p aS=aT[at].first;b8(s.e[c.r][aU(aS)][ac(aS)],-aI);bZ(i,aT[at].second*64+ac(aS),-aI,c.r);cV(c,aT[at].second,ac(aS),-aI);}
}w(br(e)&&m<6&&n<6)b8(s.f[c.r][m][f][n],ay);o(at,b1)b8(s.f[c.r][aP[at].m][aP[at].f][aP[at].n],-aI);a6}}}b(ao&&bb<64)aT[bb++]={e,m};w(br(e)&&m<6&&n<6&&b1<32)aP[b1++]={m,f,n};}b(!bi)h V?q:(G?-bc+i:0);b(H>=k&&a9(H)<O)H=(H*j+k)/(j+1);b(H<=b5&&Q&&!aW(Q)&&D[i-1]!=6){a W=ay*18/64;b8(s.e[c.r^1][aU(Q)][ac(Q)],W);bZ(i-1,D[i-1]*64+S[i-1],W,c.r^1);}b(!V){P aO=H>=k?2:(H>b5?1:3);cn(c.l,L,H,ax,j,aO,i,bw[i]);
b(!G&&!(L&&aW(L))&&a9(H)<O&&(aO==1||(aO==2&&H>J)||(aO==3&&H<J)))dj(c,i,j,H-J);
}h H;}bm p d7(a0,t aD<g>&z){as=b7=0;ak=0;a F=30,R=56;bh(s.e,F);bh(s.f[0],F);bh(s.f[1],F);bh(s.k,F);bh(s.i,R);bh(s.j,R);aX(s.c);aX(bN);x(a&ae:D)ae=6;aX(bt);aX(bL);bs=0;aX(cm);aM=0;g W=z.ba>880?z.ba-880:0;x(g d=W;d<z.ba;++d)c9[aM++]=z[d];cQ(c);aR=(aR+1)&31;aG J,l;aK<0>(c,J);o(d,J.v){p e=J.e[d];b(!aw.b9&&find(aw.begin(),aw.end(),e)==aw.end())a1 X Z=c;b(Z.aN(e))l.cO(e);}b(!l.v)A
p f=l.e[0],T=0;a H=0,n=0,M=0,Y=(l.v==1&&!az&&aQ<(1ll<<59))?1:((l.v==1&&bq>4)?4:a2(bq,K-2));u N=c.G(c.r);x(a j=1;j<=Y;++j){b7=0;bP=0;bQ=-U;a B;cP=j;b(j>=5&&a9(n)<O-100){a i=11,m=a8(-U,n-i),k=a2(U,n+i),q=j;x(;;){B=av(c,q,0,m,k,0,0,N,0);b(ak)a6 b(B<=m){k=(m+k)/2;m=a8(-U,B-i);q=j;}w(B>=k){k=a2(U,B+i);b(q>1)--q;}a4 a6 i+=i*27/64+12;b(i>1200){m=-U;k=U;}}}a4 B=av(c,j,0,-U,U,0,0,N,0);
b(ak){b(bP&&(j==1||bQ>H)){f=bP;H=bQ;}a6}
b(b6[0]>0&&bk[0][0])f=bk[0][0];
b(f==T)++M;a4{M=0;T=f;}
a P=n-B;H=n=B;Q I=cx();am"info depth "<<j<<" seldepth "<<b7<<" score ";b(a9(B)>=O){a S=(bc-a9(B)+1)/2;am"mate "<<(B>0?S:-S);}a4 am"cp "<<B;am" nodes "<<as<<" nps "<<as*1000/a8(1ll,I)<<" time "<<I;b(b6[0]>0){am" pv";o(d,a2(b6[0],16))am' '<<cc(bk[0][d]);}cout b0 b(!az&&aQ<(1ll<<59)){a V=cm[(aU(f)<<6)|ac(f)]*100/a8<g>(as,1);double L=j>=7?a5(150-V*100/100,55,135)*.01:1.0;b(M>=5&&P<=10)L*=85*.01;
L*=1+a5(P,0,80)*70*.0001;b(I>=a2(aL,Q(aQ*L)))a6}b(B>=O&&j>=6)a6}h f;}a main(){ios::sync_with_stdio(0);cin.tie(0);d9();de();X c,W;c.bO(c5);aD<g>I{c.l},Y;u S=1,U=0,F=0;ad an,B;a7(getline(cin,an)){istringstream aI(an);aD<ad>i;x(ad as;aI>>as;)i.bn(std::move(as));b(i.b9)a1 a v=i.ba;t ad&k=i[0];
b(k=="uci")am"id name Spike-64K\nid author Spike Team\noption name Hash type spin default 256 min 1 max 512\noption name Contempt type spin default 15 min -100 max 100\nuciok" b0
w(k=="isready"){cU();am"readyok" b0}
w(k=="ucinewgame"){df();c.bO(c5);I={c.l};S=1;U=0;B.clear();F=0;}
w(k=="setoption"&&v>=5&&i[1]=="name"&&i[3]=="value"){
ad ar=i[2];x(ab&ak:ar)ak=tolower(P(ak));Q n=strtoll(i[4].c_str(),0,10);b(ar=="hash"&&n>0){g s=a5(n,1ll,512ll);b(s!=co||!bx){co=s;bx=0;aD<ah>().swap(at);bY=0;by=0;}}w(ar=="contempt")c8=a5(n,-100ll,100ll);}w(k=="position"){B.clear();F=0;a d=1;u z=0,aj=0;X j;aD<g>D;b(d<v&&i[d]=="startpos"){z=j.bO(c5);++d;}w(d<v&&i[d]=="fen"){++d;ad H;a7(d<v&&i[d]!="moves"){b(!H.b9)H+=' ';H+=i[d++];}
z=j.bO(H);aj=z&&(d>=v||i[d]!="moves");}b(z){D={j.l};b(aj&&U){aG q;aK<0>(W,q);o(aB,q.v){X s=W;b(s.aN(q.e[aB])&&s.d5(j)){s.aA=j.aA;j=s;D=Y;D.bn(j.l);a6}}}b(d<v&&i[d]=="moves"){++d;a7(d<v){p ap=cJ(j,i[d++]);b(!ap||!j.aN(ap)){z=0;a6}D.bn(j.l);}}}S=z;b(z){c=j;I=std::move(D);}}w(k=="go"){b(!S){am"bestmove 0000" b0 a1}cT=c3::now();cU();bq=64;cb=~0ull;aQ=aL=1ll<<60;az=0;
Q O=-1,G=-1,au=0,aq=0,ac=-1,ae=-1;u V=0,M=0,T=0,J=0;aw.clear();E aF=[](t ad&aH)->Q{h a5(strtoll(aH.c_str(),0,10),0ll,1000000000ll);};x(a d=1;d<v;++d){t ad&f=i[d];b(f=="searchmoves"){T=1;a1}b(T){b(p e=cJ(c,f)){aw.bn(e);a1}T=0;}E m=[&](u ax=1){J|=ax;h d+1<v?aF(i[++d]):0;};b(f=="depth")bq=m();w(f=="nodes")cb=m();w(f=="movetime")ac=m();w(f=="mate")bq=a2<Q>(K-2,a8(1ll,m()*2+1));
w(f=="wtime")O=m();w(f=="btime")G=m();w(f=="winc")au=m(0);
w(f=="binc")aq=m(0);w(f=="movestogo")ae=m(0);
w(f=="infinite")V=J=1;w(f=="ponder")M=J=1;
}t Q ag=50;b(V||M){aQ=aL=100;az=1;}w(ac>=0){aQ=aL=a8(1ll,ac-a2(ag,ac/4));az=1;}w(O>=0||G>=0){Q N=c.r?(G>=0?G:5000):(O>=0?O:5000),aC=c.r?aq:au;Q af=a8(1ll,N-ag);b(N<=80)aQ=aL=a8(1ll,N/6);a4{Q av=a5<Q>(ae>0?ae:17,2,45),Z=af/av+aC*75/100;Q ay=N<1000?a8(5ll,af/4):af*50/100;aL=a8(5ll,a2(Z*45/10,ay));aQ=a8(4ll,a2(Z,aL*60/100));}}w(!J){aQ=aL=100;az=1;}p L=d7(c,I);
b(L){X R=c;b(R.aN(L)){W=R;Y=I;Y.bn(R.l);U=1;}}
ad ao=cc(L);b(V||M){B=ao;F=M;}a4 am"bestmove "<<ao b0}w(!B.b9&&(k=="stop"||(k=="ponderhit"&&F))){am"bestmove "<<B b0 B.clear();F=0;}w(k=="eval"){cQ(c);cerr<<"static eval: "<<cE(c)<<" cp" b0}w(k=="quit")a6}A}
