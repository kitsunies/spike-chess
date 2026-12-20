#if defined(__GNUC__)&&!defined(__clang__)
#pragma GCC optimize("O3")
#endif
#include<algorithm>
#include<bit>
#include<cctype>
#include<chrono>
#include<cmath>
#include<cstdint>
#include<cstdlib>
#include<cstring>
#include<iostream>
#include<new>
#include<sstream>
#include<string>
#include<utility>
#include<vector>
inline int zz0(unsigned long long x){return x?__builtin_ctzll(x):64;}
inline int zzp(unsigned long long x){return __builtin_popcountll(x);}
inline unsigned zzrr(unsigned x,unsigned s){return s?(x>>s)|(x<<(32-s)):x;}
inline unsigned long long zzrr(unsigned long long x,unsigned s){return s?(x>>s)|(x<<(64-s)):x;}
#if defined(__x86_64__)&&defined(__GNUC__)&&!defined(__clang__)&&defined(__GLIBC__)&&(__GNUC__>=11)
#define bu __attribute__((target_clones("default","arch=x86-64-v3")))
#else
#define bu
#endif
#if defined(__GNUC__)||defined(__clang__)
#define A __attribute__((always_inline)) inline
#define ae __restrict__
#else
#define A inline
#define ae
#endif
using namespace std;
#define b if
#define a int
#define z const
#define n bool
#define q for
#define a0 void
#define a5 auto
#define a6 break;
#define a1 continue;
#define aa while
#define a8 else
#define ad string
#define ar vector
#define aT struct
#define b2 push_back
#define bk zz0
#define a9 max
#define a7 min
#define af char
#define aU using
aU G=uint8_t;aU l=uint16_t;aU aM=unsigned;aU j=uint64_t;aU I=short;aU O=long long;
#define w(i,j) q(a i=0;i<(j);++i)
#define g return
#define b1(x) memset(&(x),0,sizeof(x))
#define a2(s) (1ull<<(s))
#define ab clamp
#define u a8 b
#define s g 0;
#define a3 z R&c
#define aN <<endl;
#define aO 255ull<<
#define b3 empty()
#define aV size()
#define ah cout<<
#define a4 X(d)
#define ac aX(d)
z af*ND=R"~("2bEHBA~~%)BBBFCD6FPFRDJCBRB=-"	
~/KK+]0EB"(3k`HmhPOfhbg;Ry.`*Wut,U/w{(=;_YWb&S)fy[JZ(SlFQJ69uK5HC?3>cRZDc49:yb~s@$"Dm&?&::$ 5 L*Na&`I;Wi#2kl%CTl'uc@3Dcg	tK2jT%'eYG:d!p'g`z8L7f-,0
?>0x4BYx#1y7s)Ot :z)pxd6#M0!$6lA3u_97}lX/70G^f1*i%wt@FHM!=s\/ETI47{N+T]I(AchSS_(b]WrMF5NbX cRm{ {k(y{jyb@*'LbZ@D1/AW'38-_8Ov<Z4c6{EVpN>dV/lXX
<
\'nN/X*IYd.
K)cocARC&n2Iu5Q8FS`ngHas~v?zYhTEL32k>)Rb 3L71d.8]zr03
R(.|`t'"yFRzQ'W!2$qq,2AK|Ks WDV75O9
n^U[851$q\tUy}gz5<U(sR~=`PPDG:V0Nw25&Q*y^sh:^_ tr}ORz9Tb9}>+!qua,1sZsE1s9/Ng2Kg79Nt.>fa+}z?>byI`-~q`
J^]ZlA@/DLS!vXt%0Z/%>?eV3
	FFfR]cxVo"$YgM[-3i18A"KJ%OQrv`^HTbL@PQD!@8,	pokS56M%mQ!I4c-GU-YwZj!jDwZvk*8j@6up
DhTCmO9K6xM~0N6T<(?G"mti"%(K)}D1E4'e`_:uS}ajY:'1Yuy'C)p`XLt?O#i#ymz@BUPu&%W*OyZzk^cH;UC-<J	8-@]"rc19:M(pM>(nT`Vxxqsjy..L[
K@BCqD1TH%|vsGSR)c,ec$OuzjG6r<-=|'pjI`x[10^W&~NpDzGR	J'MDlD410S*DihmURC';32g5kf:O7_>	g-&w'N4^HOh I6>b|IFT@Rt\G3\2=.Be-:Y5mAeLHIR{0KUCv3x9[XZ1eD&	`Upi&hZ=y;mR]n~^[=HA/x=ipwYRVWr@ H5GUAcWl\Ekm&d
%U7T[c]}-7KJr^oO]#j?)By92Rs./Nbux\Rmj=Y3U@c1:1qcM';,=		h\K2wa_36[:Fw#d6O>VmF|(F_eVayz(C^SQ	iIQ#^3;nyDFj3HnA=o7mZ}ET!:3m,FI{+xig&9U(U+7VC@/>F!&HrRw.nb:|ZBMr!8[?QN,u{!Ms#1>#=W(M.l#}qx(l\JQ
\TEZ8jw`F
 cC6TK&Ph+va|vO@*Qi`{6/w:u_"[hhd{9RCZdyjfHEcuypk5T/!0\z~S|s;;Lhwo$AbgI<$.L}:<rnhD4ScG2O-0|[P(R2gM/6fQh&u>l$)st`MU!x5>leZz	G#
$FH4=ZrB5[VU<?A]xQAyj<R(" EHTmz461mce3hg%JpW(v(:u:E/iUE3iA npYKSu	k2BbtD/m'& vj" d4PpBBjJ:M"`((jj`974m=Tr5%G87kKNs&g/(VPnOw>|#r^"NVO+0W m3>qA*]m,!9b/H$[=Z}"G oH	08ip}pt>%?AQ<M8q7wT;Le]`w>{\U]=&vCc4~W]Y<SJ*|HI's+++Fff=RRP:f}tcOR&K!:cC W6335oH~~
5>63T?O0Fh^DaV0"pRXY0DX3%dD3WCGd+F9e<{9M2qq{i\Y{C/
*<P_47#FB~#"CW0fiINCc,].^Dm)1{XkSbt^6bXP)Wiw	4MSWD^OEGm9nJ""/7#TO`qvIX/M!b90ueEVNcu10jja& $Z-rSG?V|Zq		r?0Zo(b3:<RF0rkRzCBTQo66NxGcAbTp?o5
\Q#0VA"Q	,$=UTSm2mB!<;+B&Ax3`,QhEw-UX&w]}8KF(cwI?t:%n8ZPP`YY{'sG+yD\sB/r'Bp+"(:	HIVP3vAKIR|-nmJ;m/L%LDp:}y/R..iJ$<
NecxrB{&->#Vqd#\|QBcsa	d=px|$,AK[#xRG'n" nz57h_aU%e^KUo_v`B(
EP-4Na	Fk>`
7kkCQU}Dp7T<VqRAX:;	Jn!Pqvb|c_[
T>.42Sfr65YHjG[za,!l]eV;f)>ImgMu}a4{Na6u:	:5j"V?jq$xLcGS6W(	AF+t1j:uB2Z7}_p[|POOWw8u^z	&yLB+	Yli_#DG8fpu BnX-AU5)`;H$<M!(cZNr/%Mr>zF*.70:HB:N*8N|
%qsOyB%dFNm'#a.},TrwP7pp_X*cS).Z|V}.7Hq4$/9#.sT;quWxI~.lMHQ!2@k5j^`'?]1G`Ov@;cQ&1VrEqM  a?Vr	{Msmw"I7&5UNVB$L&Kl
Dz]D<@j_0I-5>0tmO)Dz6m>/7P@q]"Y.1N2Y~xF<'AB$u$@,nnW\<0-Jy}YB[HoA$!p)HA_Qj7+W"f]^5^v40%(=pYmC#G{
7H w<t BL503X1>GI2[*a+Y8o{0(4H"V"Cp%\vl_ b5H~3$XUD*}:9h.e4.3-l#f;#! czPY9:7p{5<Az0K/4pF{cHG4FWS;P0d#HxJ_5qrPO&x)#[5	zd^daj]B,!U
C;#.=: juWKm m|[zrh{gvQN0{#rG->E8UP.g: xm6l^d$u-PHB7V=;4]B<dnm)6=2@x9wB46Ma>^!|/w7s7K^*|qfG)a%f^cQKzzvP<J^yZ@3Fkw)[,O^?u5@A^}r@us!@{w"zNho\27YL8FeL~l'Bwz3(L"
I^K(4dLA*X$1,Lx3{ caB#e\r:6A
yP~wCG{To?"^#3>^O?+T[=4	$Z}?zu<w7 B2
Sx	2`)^q82ZzG]Lo2hHNpH:U2]Q
r'@>v7x	!n,ii7j86eN34fktVE4}EQ:{?|m.6E|EVqg:$~zDOr:w0M([Mk6S&4+JTQ0:5K,H*mVkZR)6Q[:lqs49*um+ZEq-*T6Y	9i(yfxD4p2
U_~WXr
 1+YDYiWTKHm=>0iHQb1f[s:&W){EwQkkGW?)fUJyNwph`1tdbAzKD\4-Y}]qbDF,nF_*u0;cqjq@	qx^</#n8aZ]0'LaZ&8ekuZ/4s}XizRU*_ E9dOU\!0W5: -X`Sd3,LLgg1p|4NTOW(W*sJ|K\s\7kU	pqi[=D`p=Zmyp;_{t^KF1|>!"j
.OUYMV<^kWc<ZHf
^'F@; 3xfJ/=6x<;A^&9/avc^1#6\%+;:'v%Uq1AJCb/%?3< 053hz:*fCB[&BBDvx;REU_./x]A-{eBAJ1k*+K:eUmDw\;QYryK7YR=da5_PYG'ySBf1
Qfa2`1K"%xv%f+a'/<')vy~N<2XpgC@J
el{Av#E	(%V&nXwu7a<cYV^'eDwd6I079q/'4gKQfPqn}e'0EN!JhEL7_Rs}uzdhdpHJ$`a,0Ji`Au11q(d_)+b	|X^A]vk[`JY3+ <lFLy_)5nuxPU$zyKOLxAY_xe1m%@=
o!ndai]L^P\~!CO[f`XF	 bX,&CqaM=6$*;_Nl@rNQ%Q>!+z(h=:uKYb:l(vY,)$RpoVd#Dl+1KxI3"x2e|!*\SD!n{UbtY &<ZxqzZ+@CR9}-b g(g$G1
U*s*<&J?__4dillsX2BWG}o
^QcE6|al51a`a1hB6W,~n/\9<YO^od$r8+F:iV)O>%SUbk&t
[rkad!a-\r*W/m4	ceSrpPQAq1Uo]4(,hMDbb wCPd4McksbPE="q-XitNgYY8;|Ed>B+Ee~CA2_BC5|_>@O[ShY)~!e/~y!
2v9x	vcVZUxD#ivy94VmEnY>cMELZLN\]^=(;N%IqI7=O6!=Ij3UCeFtg3cKy<iPAG5C,S41V[Xt;ueD7dS_2&e0+cp.rH;s;A6T'HR:7906i7uhz,]2Ro~dW5>{5ndISaVg4J#29wq=,s{y 4^p/H>@'wco{<-;ka8aF'\T]s58C*wk(r6-kaHu48!l.[nFmX4~o]pN0i`$w{S@xnTwl?Qf9nSoq6\c'9em|!X[#ZpFJzr#w*q3KX%^i)&8B1fr>	_@nmnaa<|Dg/P<bim@dir	TV({(dE1\PX	|1M?i-	>~s@TnhpWMMzKoO^h5,=c2QpNt!T~V/|4qS$h^x*4m;;gh<ne^z/-1w#C^&^W3)y)one,|,9O7pcJ\XGUIv; g\=v82(%E=Y-MkU9.Oq+Ddcv? 92d|@f}TLM#`H:5~lAv_
9)Jxe\<JZ%_]$|budmG/awAiGQnbRa[n-SIa#Ht^tsdnaPo{T}	
<pjo7?]TFG3lHpd+~9	&UJ:	m4s\Zfv'VuAA"5/8WqC\W-jQz{cC 
xl5:ZUJa?jh1CrNC;djHAbFCXs	qkV#~s>Xs@SctA$ZJ4nN17 gV8MV3z*xJ$'B	pB/fH2 .1POlg/8T*_cSV[`u?bWdL=I7T?8x&uJFl#tR	M[8J6v]>fY4VeasV2xc_|efbkQ[nCsGBKVoO+cYrFkT2Mae+tY+e*g	Y|M~X
D%!44F67lEi5aN!nqc1w3WU<gXQz!sZ_8p82er V$gqC@yybm,q=!H	3>yJ9wGY5pXcI~8g +?2BdIx H%4}B9c%lo#0a.!`[>Q;x*L96z;|3W/5|IBV8~c$H[2Z _?D75{ZpORfH8y&<x[N[E;=,sg40Rho~fFmrj3K*kVD^fO8_OD6=7m4VM\;7$g?N|`[[B7plrtOsP)^:7MwLd8%A](S7>,s9AgOfK=]=#h +JQ]b>$w .N>N@>qD[GFh(.uc`Fuj vt`('OZBzUff:NFPI`B8:aNpC(&yGFT}J6DS!&ydkfl}n/W(r{vLJI,]<!I!2;09xE&LhoPGF
]G<}~$!8?C~%|\=BA.;OuZ2Q|*-i{RGDogQ"+SFH~t``0
\'n3|VQ5i]]O68l.R:3%vI{{N,k1fmF/{P^pl-'R@_YnL01h@Y:+daz;NzlrtE:`+;9ekKj$*ge _NH)B!rRupMx@`@QDIM,tO<6Vb8,g!KAF]dbwud7O&$9fCNm$\O#
MO(%=apE 3v>BvT^`<(BbOC^HIuIJ^^\f#_J4BQq_N>~SRBF7w&iGE0+Bj<F4T-p8ZgSB/V%~	ttUx4{qP[g&R0.A./w0_~=`[5jUt\f+G>F<+eG|,<!
N9farEeSd;5Z8:I}x\EN{9A!0+!Rv}	)h&[WT/{/qebyl`;7@Q?L[g(#o)2j-gl}+o~!?#sse#53@vI,p7zC	Q&^>l}27*5&$s0 Srr'UAxG92@,(o7(K0;Wr_KQfE=NS.AC0	:(xvY$	UjRY.ar)|$6\+v| 1?YmN9!Y\k;Up)1C"7@/Rt87^m.)F_==($d-KY!=K;#F]rw-yWxBG<LQ{x%/?wG,9mmFeu+&DV<|X{4}>%,vk_!XvG/lxK	_Aw2b	~#Z!h%cq#dcf14]B-GD1)wGd	,:#GR@08^~U}9/2VCOc/RJn'.|	Dw[>VLsK1S'(#4Dt%Y9,u.~Jz`<F/K40"2Sk i|ZExg<'h?3KlyL
DdI^5L]15MS*:g>1:olB=DsS4OsJrC((J4Y`*5OAk,aHAnvqb(GloJYpqq)HSJmY>F_a+6Somja+NI)	9-ZA2}O)^5i|XL'Y`{doX~S3Rq|qJ.'7q}Q=7*3KaVD_xf&.C|N]wZ^u]]W0a?Kl/)K
1v.bk_PF'uLxBjL9)m^>uSifX>Y/ZINq?81@UwyR\_)L;]{hf+r`T|eR0*3gr|r]imSU9hakj2hu4X!h?E*92{mJ02YdnbOSfiO!o<:R-#gE5Yo0vf&x8j4&@h	8=eg]XsW_	7~
9if:g-&xm|*`OvqvoEqH4iO*cW;~>RAC(fD={U7q0,j<mGJ
";"-b|ET|!|YD6vZOt];uE*OkMmT#]BY@"ksSR<[
9*[xr V=yBU@o=pZ9T,Qn1eKp8d9 GLojL
W%_v^JZl/=]I
$Tv
=e&346 sBB(ggK!Rk^y~}gJ"oEg;?UZ$[Gcz+FUWv"70g!k815U'"Y;)="X1I[w#ew]XkRB*L>),*9Fl:NaYo*)U#I
M(q^{H_ ,?;CI5gC{Zd]XN4?'c0	:_	mJeAR-yx5J6s'v*zk0G);cH".Hp~?W "I&h4=Rl3m=Xj;MB#SZ]JpGGI}HUEN-D.1
.sztp~w>WV0OK?0!3`,Q1Y7,.l<?$)so (wY=n328SQ^{_6ZVy+Z]u`>eEEdCt8]5(a5Vi(3LeuME^q%{*LlzQlH@l
O.7v
X^4Fe{XE/oq(.>o?=2@'ouY`[=zU?z%Of2nBb*@K*E<@;yGu('Ia)#@31=	=!/tdFYXalY*tQS5"D$
e]^0Bml\<&=G5n?ps;D&;'i~MjLy`AgaF&X;\_Y7Y4Vp{\[jo3tJBwofI:HY}GxV ?A!*HV1*uO]SGG,\MrG]c:{hj-y_xAQ0R6Lka6e4Tli.vtl$%jYET
iuKx	ZX?lFVIA?Cl;hOIohDC0D.a:QHOeRUPlt` >P!IcJ?Fl)v<T<9-sz81)cz\(zTQgTLL`TG*\
V ~)yq;]]0|8]'feDc45gvsKqpLNpNE-<~jXsL}]$RiCAmIqgjx#Y/cAz;dr`	6-q(#M[46V|(m0(_u2x*BZ+doETclI=&AUwT>o$"[\N.YyCdx
2,88P|Ln,)R5O_X{'	w+`Y*8<AOMOUVJEEvz4d,&0, dEgTOOAJx?wgY)l6-
g?VqZ
+lC.	3)pP=)@N:%`{)PJ@~FGS~%>o$'eV9w>8 8SpGJ#?@S.a L kvAa2;D`iY],2'[6*"dIAp yEIj7=,XL=h0wNP;iW7#+)l&CBJ
pVv{}R+CKS/-0^o::OQLSo",8Ky)j7$Z|xrDE5HpS3W>T/of+E<ILdTn))#>%\Q e}7jDx-[=X7dYkF&4!$Ja/iF~N	=G{mg(tBSu3~2"0czaf^r5==!7luI$^:nW\|.$ij;ot}5dp
j`PNrZwLROk=xPs?ReL1?~gB#g@i.bxN[JxG%Qr`_ior@lw3\y(I?HVa(<ppUU[PHn"n&.8 Jmwu.7P2&!]m~\n$d2Z(9_u~`X DR~`|>mWH 8SS<1P?8/:^YWgC-n+aLT<=%lR1+J-PN%KU}!Ha/'vti1o2):E.10 -pc/8,fRhl.$E_H-T=qh!rwi`pmY.D!Vkt?j`'#^~l28}Q!bWfhBx@8w`dNsr'!}v|;{[/!JB S
K{v`jg7MP%h{/U~%9b^,1!Xy}311lR"Dm)MtT6i*"yaA@gzh'J'$3aeiRY-?2Kag/3b=CGt/w`nhq	`?,<j#(eb,KGwj+bc["+iMs_VQh=xkSv<|dIIugagoJ#&rli<B=6y[F?Vz4$; (^'xV<!EX:]0HlK &LeNJS[
9>F69W*[&t^Ty:(oY;[	BRyXt`%:LZ$0 w5#v:LTtF|kS2Y:;#X9wox}HWrnf2@1$x3T-?{@zS^dd}}tU	szo$r)*P:SGn?C#'&%58$cJ fYA#X~*.s)}
n"O"HwD)~B D1LtGBL(~Cpe
f G)	MS[1W+z$#$s}MZuZn,#yFN\%R{
'5v~pA3@K^&COV>45%@2xsI4RFp)nQ[@$%%BU?8lT+qCd-L5P!"I;JjaH.XfKy^Sm6{`]1M7Ej@Z3q"_V<@!V.-6HDn@XPN5Fj~?G.;/k"2`rk	`G[-!v?_NiAlk:DUN6_8tRy$k,R4G@gj1Qy0J@]T	^y<!0<lUc'g%g/]Jw%G*&l@/_`1S7~!J*<Xe{u!0dHthe=Z+0kZlQ!UYI4#5$>0etwr!9/fO6-^c#aj5?S7Xxk)"JS'wJA]9]kXmW#(Bo[jlt~z\G#f`y^.kBC0ks
]LyWTNb=)^$)lCu.wn:<f)'LD5VV!S>WtTu|n9&uv|C6$EH2WVsdk2FH$AEG2VH[{EAM,3bi#RSLbd+5`ZLz*G205n<[r{lu04	H+21a37'8#XAXec;6^ZlTeqBsW5?F|g7Ke)HJhd6.IEtmSbd\UI_ySTeGuFfOIlSxl6qsia-Du<O-.VU^GD&Qdd.X:j,:kYVId]nb9Ge.?vnw[K!2`_G@LbPe#|=C>!B7nO`CkJ`m>Jb86@@eD$PBG=(^lvMq	p^ZtEt4^s/d|NY5?==]hK\l2:oEx%a/Ig`E( N"&rkHA`SkV{E{>.x
iA0NJZ3#B|{3$0l-
DSL@JN#q&LNnq.%B5}3T5FWzWo9CO6W8c2|Dnfu{]m Hzq%Qa1oA;:W\'EV5$U 4LV^<;S05t;+'bg}hF<9jlYD`>CkamAu Kl@rQRj`rJ/?;;H~f'v]"tm>S)lfEws	$5P9q`#3usbFza/aW&?hMUrM{ _!<NHO{%}^20PG}}a 2jh*c=YIJ|.#mN~u{F(]g4T7Y&)g]Y.Kd{k,#eAX:@^Pd3&*i$UQ-%+}/[p<:l/T6h+;SwXE2RW~Z*mq{:cx)|/EFG0=p/I^;2hd.y_{#qv}j(trF,g6:t'&RAZ&: 
m9\1D-C2zl\@5M_2=~Cv#@6"D(0b*]X?GdzK_DdmSvY^I'}!@d?!^5pGX_\T[+ZGubuGW
x1t-w\we2ZgO
`	x9PQd>{0J-vsZ'jltZ/-9QU[]#}XcI/y(h"<8H+Ct~~~*B@ELGBn9~hN/?vKvjOWzl[@gqwGey!Xsq}8FT'$vuv-_L_N|;5!	yVe*QbZ8D"QA<YIFz'q.`bwK4RcNy@mxg#[	]XN|R9/G2}d-,C}+'@1xeLr.hz^qD=
CvwsRt|Q00h44ni'r]g_xT8]7T}KI9BS^s<v/)<wY\LpY\r	]ELbLE6i'96._+N<nDISK#WVgPa
g9a5}C:2WiL?m7!X!z>g
kVlVX3!@+CGa@+PUP+L/;Mrp|2} :tLd'/5VUW!D|c>hgdzKMo3L:|_pSB3C/+5
[?fME	+N6=ll ^*}6#<[t9h	9Fe>@6K}B1 {oxh#"vAXW6g+V/*X"mEDI+MJN0wM*'/~~`fYHU,lni|=dJB]$Z';$\|}l"vdu#l056%AdM@EJjc2j-!}5		q>xunV+d~lNqPj>xHAUZUrJv}9ImK3Dksf[Qq_* 3O#){9j
H_"Uw:9e`DFfCh'm3ZDgmt2q]!"Mpj#S`Zblqb/rgmo>|'<'cA	mqQK|MQtoR~{lkhvxBP~7.FHssgZ3BD8f885w<PWJ,%F3D<c'h;ff_=yjmWED'.5f<z|[TuU,l(aZR:yL!5| {:-~0u~=OawbuoaXse^z4|_>$CN!k"~ZKGd6?D.vxV:4Q{N"NjCX+HJv-W298a;?v1*u(6<8IsP5	}7l]LDM8=u'eH%J?\~eE;j
^bbxATaEpo-YpHoUNB71_ 5>l%+@SaO)I'LqL~27bd7G]@<-3]R_9}:T88|h,JNb0'.pZVeGU$=oCW%hn$jP"b\=u]6B[ /94N;'f/]8[DyL8S9%^_M|8?'pBhPf
gOn(o&{Le{x(<+[#>rN<:w+v.H%A3F}=0@7Cd'ZOY67yh	R._*::K4byN^xl9rv,N:+qJgqKF}XS0qhX}>4Xhk|#Dk]r@x	>N5~dot}p"(Pxq35z%0*|<%fF3fP+r_{
{cf=$c,`.
{_t}6GN?,8I7:c095e 'x6e1VciqKcN2}BUItofHiiwHV<(#gyB^V<Rqt4{K-[(Ay~}S'	HNf,Hf|7K]cdGs5j
fcoAKhM6|/dPo\,wu%fjA&0$X}X[hLm^y:V#3X[X=*kThg\iuP6U'EA#-TVL9v5rhK[?.}_~&Kr:.&YS+z_;N6z2+m{5du;Scwlf?>rb59y&@_fx5uD.V-R&82!qv&,
y-pEgZi
lKM)>,zb.FP2P#,geH,dH0dyRE{ {cDp}n)QSJLDr%;b~\bK.*LWKNIEvG	t!{v:4+?t\WrnXE2;W{t-*O&nNaQA[||f|8c?0eqlhqJ7FR.0BkR}T'*Zt[s$|X[~-"(l;.z(p2-)'3qRPkg?z\ a)JxXDM:pV_	f@:b1UwZH)QNL}VhfZZgH9%
P0P:4k#?<6nt[N\nnk
0VK=3]b[9nZFjSQ7Z:v
t=kC,AzrD%M|p5k!'q~YX*<hhG#;KrziS	Ce((oh.]Um;p@n=T	"p0%R6yEDdk#BO+1vx''~L%)CGY	:B;o:;]w7?.cElts4
ppqccx&"Euq'V'BFw@CLkw*
O.2x
~AK#"v|Q(Kv>cSiT0v	@w7J2=:6l]6[.<\scEoJEKpP>7NBJ(E#9_mu+7F@sKN?8!|43$vlF2"EDS? TSnaA	w|kM4gcc\e2	Zw27+[E}a7QyM)$~lQD+gcZA%FRHj|T_r8SE>Tz]xlykKPoNL!kx	v4(_\As&?EiIY'z2\8VO%q-Zb>.P47].UX|!dd=?w!igQEd9HZ?\NniX,`C>\<~Wau$?CRIQO_G(~lk$J|q*	ee<z~;a:xh' r?ZfQ9~C_?>Pw<6J[uvVG0@AO<v4\e&At[3/>8!6z~I+mZ6bU\}3(PFS!E/O0,0{X	eT3s_j5fB(Vsxog_v5s||?~a*]my`9!R3v\8=-zFfw9A$})rf}/!DGffv&+O4Wn{n)u8P'ZQ^r_X(RiR`1dD%hX[+g7W S$v*HB
<d"0?J?	`)'Pl3=8YML8 ;#xg_d/rxib3Q|;oXx1E7>	{h`6wYm:YX)QJZYHj4lzkIgK+H@AC@S8`#%*PDe)JF$h7W4sHJ	:cBpguXpm0Ia8k%Uw}9\[DMG#':X`)VjV-"OogWe1HJc4_s;:|Ab4FP4f9/y3{ngG-`GnBhOuJ@^Y2)^&YnyjerD/:\d2+(!3mA//RjUEGPTaJz}NQk~g-?w"G2k[Sc#JX#]lp5- 	Mt	$pB^bB0Li=6p2t/f^?~jd^CBT>@C,@3vV>vt\QJ]Vg?!-S7fXL.YU*NjrkK\RO9N9|:a`Ts,($e#P^_;N5+So}|H'Wn<j6l%4uu~@zk?u!UO[<3hU[Xo1R^`bp2kLfOabzqhINaR%NXN{J3OAizR;=_HqJwfC6._(qSLW:o"=a.{1a`Q;C>?#QGeW5n0|r&].Fn%@eiZg$@K$Y:j6.>D>(s^jo{{IFevw=Be4F;`B<b0x)$?tysw*2Kl>cu-#nIxs:^T#Ku72qUIOg0
yJ#5H/C\fHjn`N/vFHQxd*Dw+AzUFeW)wqQ+R',td,ehHkAZW[;j
|HtW/qoQ`Y1*p5G$ox'(\sw1,{ML_Sn2l=4Z]!|lcI]OIK41zVInUfs!qw@,>x9+3JZi
9IehI.4*:w#EKn~Dsop=|CKDQh_5	yDR5~gR7v3 J{?uA'X/Oe,d9GT89213z''kp-}.-xfFs|Afn#W-A}d3IXs3Ta|9fbI@b?08!G#*g [
_9^YW2.UYL504FLpw=bK=.7wOFy~|aa u" VsHt_ 	 W5$;vH
Z'7;hg1wqOv}99=!7Q>[c{#d/	',;d
Wi45uObp2\W7bm|]?M= gc}V+<3d]pVqjI 9~"7?G;C~~	~"B
CE>ImGeC]B*.~lj;e+`EnZ BimLNa9#TCUIynI<iI\{cM53IZ:+/HfuUT+>Y]'0eB\	Mze+K*.<6)#/TUEA%~x|3&IZK~(q0eHT#h)DWD#T;LBx!CR%x_]I6xj4&9FNg_1~5x 6je&usf9%3e=g%h%sF`UG6&CY%M)~B>/hP5:4>sf?j7H*?]Z^'i$tkm>k$ye!$j0wP
qv>?B<`V_R8#"/u=Z"ey>eddwE5BtMzb/X?c0oVWx4:>IP{o^hj,vd~A^j?mu3uY#0QAyHOMU *`mty<I{	a)7b>ePh)!f*BPR:m|)rKFAVOrNXu}#v2C Znwl*Q~]$@vo)rqka_^1z?qAD}2;X-<>,n);:,.cr~S F, o%,#	YQtu5>"`(6ygx:-W{
:1SgBJ{"!#CLl,7Lt	e"?1rvn/tWenF:1hC{~B6an36n>CzqnJm(Dwh@APo!S1I,hO:QLrqkhJ}U$<,9X&|VlHI2 E)e;O0<,58%M~V3 l[:K8=}AiUGt,L4I2TO^^Vc|JO0AHWfTbHc$X.([>0'u9(_Z>1P1uJUT5!zE' Ai0wb}]8*M<t'?1=4K c	:"vF(/_N9LHt{zKVssLBU[=L/[Hlc-NG|	;5Q%s%%;W_b;{4_^:O5V$&d{_ 1,KK
aI';fs>47VbC"wGl	C]
/6i).B&#W?K_]}ON{%[ O9u"j$h[qRHE=+p.\In?F8*u\7,,B5Ew]5?v3Q;jL53>is:X[uEEgRuF[_VBi]^C3iVj`3||gf(H7q<!+oQMSbV} 3Q/m*G?/O7(rk71EFuH!n{D#tz~ (K0(RnzP?[I}  \b-/Itw~XY<VP8+z<Q|Q'Op=pz@|F'IOLp:$Z9XGXfy6A`Ee	qn}M:p/-Ihaq*60b|^p:/D,SQj{tJk8[\Sm)Z-_mb<c;*+11f	B,"tH4mw{onu6tjC'5h&/AK	f*rYuu;O47tmnwb>[{VN7]Qa=1>~8:tL dQhNrxY0(|dlu.z/R6JQ&,% &=VsEB4[]+T3 t{aAr3$a/5SuIr)1HqQ[LX0q`;,zF8N6Z'7V2P>,yiWz)rIc*Gs+@TEc8uz=<y
HOb`Pkh#J&"GIhG;$;'hvW	k`y.'l2^Jym->3v4UbSqa~(#Ux1hgSl oKV0%<.?M6sSC`^v5Af}_XScSg3I0Og:QLD8ti$E'22YsXPp#s@DO:|NnaS*,'At7~Ocr)gxV.t(+M6*?;wZz>1u(oSVke`1RTQgu?(?O+/$V8!sY&@THGH0+q)Ke}CB}9]!-NcfYfr~_$`dA;?73QO{C/ZDsS5/uFUx}F*l%-t]>3r_KEL!Sr)_
 :] F5~)h'UY_3knh6}q<4%cgvcKJn8$(LA=Qj6e`oKx4bG?V8@8~
RZv-zO^R:k.>]\bi^A}cZJLVs~3leNo=SDLc~*;gnA1aUTMdn}:YCTBZD*	k+4dZH]y/eZ	]4(FjT)f*=B>aZv\{%<>V&0gHQQB(>8SQXFdLw[CFcm%$mHV}JzW%I&7oZcpYjMkiK*`ueJPv@AYNS.78(+
/lVw:lDiK}GEwY?%qK.v7vW}MjC!:7axc$ez5|#U|A,T)pB<p^b_*>+;/G0nqE^5fY88S2~dtv < M{S-I.P2NkzN]t/nDQDf^rCiq'A$prE\?z'*YVW-`<LO,q8p\9'U0|Rd21u.=T6SF/etT=={{(hW9Osr[eHJx*5:!&9a,1E2&tH.PP~By\*"$-/-u=},<Ui/f&>/@cNWnbt`Ab?H3{7qQq4w`p8B
=Zo,+:owA/b2K#%u'C|klVU6	G,BMO~G|L	m)8tYpYxV?l-F"2;F	o;)	5mg:y2X?aK1=)bOmM(mUr5.Qv+9j;9zM1ydkNd[L9QQrw'F7ru|2My	oHL;0pHv#r,6fnlxVl>|\sjL]zed2~	K.Eq`=nu~k6e^C*3+~~0ve5<D=6P8em@TN]IHsQW"y<i0pA;z/9Y- -f$x%Gag*AMD.Km:Y)w^lhJ0K#JM ,`$(}gjsMo%NcM-lLEoXfin@=[
vj./?UgZg:V_irl/?@	e"*b[!<T JG<\]_)877E .V}|<tc"J{?;vL}e	\E~~TT{sh9Om00Wh)n)F7l}}AUt?N~+;TS=.`R{f"yWU)yJ}{$r66ui0+ci7dk*?vx`Xb}H
Jjp.km.b'GqI+7!Ww
'@yRvGr;W<UklN4\3l'j^-`=5L%swGsVM<VDR1|M+knt9R	\;%8,Zyb8)ezB:5-i&Mv:n]2({WI^|z)lz}E&z!ANBCPmHq"sGp0A ],]W?7y5,<rgEtt5\_?<%c94Oq}xiAdV4n{:.Cupp\iKN8n:u$v9K{(c*~miAD~.EY}C*g4:wLbl"?n'3DwN(m]R!y~S%?5B
+^KqHXym@ W
]2om|\t(g7),7QhM	jsEBVQXtOBe6'Lt:hUMUqT]:!&8N\Q%B\^XI64QR\!lv3eo'lOWBa]o$
cH16PO9cdoI$d.?
]35?B0X]`5[R$Y&4%75LHKsiaaV4W:$Ekd#)FJ^?0f0	5HqYvSev=>,*2l7f7-u{&0`?B7[[cXhzkJpGv#A[
z/_N{Z>b`uR_os-h?=UX)4(n;iUa?~/:9[
$>ew77 Y{ |C.&F?\	fFv!zoJ#HR,qL)nu|D5w&QV
8,a!s&?!FAjC<x#9g1(r@o#{#zB#u#LixB2C5
jy|n^Ze
&%I#)L$zw@*<rPQo(WtSu<.eMwe(nIV>+cF@N#l-2nH @/^8F@qa6n>GmnH-Mb`HB2!eHGC3DD`aWrA t*%e5rnv@b2I29pLv17F,9%?I,GyV0}:*zSrv,E)-4D_y( px8stvOoW<znZ~q<<QK`E:LQEI;3-J|`8V``|#CFAh\0\]o=;A>0cuU	ihw?-3Lbt8~z73t|Q(qBDkGae)pKTrC)jRA-K=hIK2~M$<u6TM' czcxf"NS+[x#:{	>
gHd|05TT,u_iT]-:MyKzDx |V(VaQ0sDL^g'a%u,9dcRP]B	"VF9L]2{lkwO~ZQ)CB^Mch{J&!%Zv?h<x?3j(`S(nG@stmfH[}Y|Gta*3_d}.4@ap%/&+|w_ 2
p8Ov?XvjG$(BqVe>'I8$=M/!\y]wn*\*D56Qw!C,N7-%gL=th)_W?{;|*6^o3%J|2UN%ziZOx?~9z<N=;w'~Hz|v6^i)	nvy0iCy`q)=raZBAw-@[|lJ2Y'hUB%}=b[@47L_<v@p`naO<=O?zik0]t8\yG
6<M .gmB;x%0E)P_w2-;YL30GP<WQ\O+RHii'k=?2\~d?]mUM5_ G>d1U"3;/tPjlk{h_W)^nn*:6<(f/VVLIPY\=Mn)9Q1m.Iqo\a
D"]/x<X
qq}CRLq5t@+3H63@H,uc'fIXL?S	!>2;y#jL$c9\<Stx4%h?M%t<p}Lf+KC<Ik	"t}9OdVJ^unfk(Dc[jB^o03g,_lA]CiM1-i>1cwOAY<4x-DDb]t+@yem-5c4n%b|.eV6(\j	"MWr	>llFiLVI>iEyvM$;eukR -%c~~d.+
1I'RG*`;da?=rI?f89TJDEToN.Z(`5U]lF>zY0_y=S:JH`\UriVm-(guf.V6=beJ<Fu7$0fAYVvk]L{9M|`{T.NoJYE7`;@c cVdkZ]	..
1,1[>b0VYh$Qpp[.j|tr+DklrGRd8"{tQNzXnTzCS\DaG!3=0((	%22$ttG&)Q:gU9\#<m_teEu={/3fOM>U4mw]ICjpJpeu52">&<io @-E:boaZ=)kp2HvDfn8Y!@uk!.$WUv6.N q7	<_M`=b^_]V5w+<BprSuaV9o8|^G2:3SowLN$g|w/;rh(k`!4XGYv&WS]}%=R^YrbD_dg^L"%z-fJ3y\Dm(t8jUjR!1Mc/'+$DQqfEpIABa[!2dyY*Q+
]j+bULZ4 *4&FS$\8'[*`mMrD@$l.pbnUv<cUn}GRVtX
f3xWWN6>OE]{`%Jt?_uW2>u%E+)z,KURY:koDI33Q|93IZm+8fucwmP|~pLaWJ@KN~hP$v|?stm7Q]=s5H2wV'2>N&D<l#>@o\WXWtv!az.i L6@ _0zq'J=oZ{?2)-[Q%tvU$(Eyt7 bse=[w=W	cAQourX7EczbLIX^j-i~7Af_ <Q5DtSQ,7ky#3\xSVf\x4%+Rf 8KZIW[~ik~J$dJXYCCt4HCu,/+#eo4XJn4"e8`BZwR6Z65MT)@d0`KA(c: OYePFvODwSp`Z	dv QD	c60<IFeBzr1n^CYE9ezx"L=1=4%XCPQPT|DD~bZk'Y\ybg65QqR2M!,kI[DpLX!\54 Y_Vrw0{r(8	^wi0Opio\eO
?YjauE@JLXj6jg`MRovwp%ulvp	%Qsi8_!v'b-&t(<c`k2|FN
W`
[i+j OJ4gkL+K*yFQv`d`\;N)|C"Ft^~"LzhW=5&=p
rP.4EE	n> O',4BeTYV+b?s.`ZhY.b[%,n]z6i4egLWL-	S	BcXcw[BBAR?o.K	eY:}jz_H,F(K7Xa5@7vH/y/m5N+K0 Gn8QGGaOi.Qp,1aDbOZZQWn331&H_h&<)Z`U*fE(LhOy0"$ 9Rg^SIL;*WX[wvLWRaKPzSKWmHU[|:=dU~z{Iu_TVCq+z{<<5{Rbeq\N@4:&esnqDRM1
7 q',?%e:N/ yEaLE`Q7'@5%
{NTa8s &~!51uExY!id+xtYgC-,cZED{H4iM@fmJy7|^)zX7JXx GL2USe.fNK*69O'-y#	0>5r\Q7-KtJs+@|d}bW:z%q9f2w]}vkhGs"NrUDL%1:$Nh"]>$?4k+z+d~<k$0,ky 2_h1&%x8iVd+T@B	o{zD-,.Xu~N_lQ$Wrwm
dN28F+`EBO;(N|mO@lezz*s"EW~ou4i9kIeWWS73AIyk.0(#hR*!uWT"kTEW*84hswuh.d{/!Dv/Hu\~w	6-*I	/99%Xc.e{K^@oVD8O<r@N5Q#NXM$cEy<rBNqwfw5:?W#Kn>Ia/Uqlw$UQw`F!\d[w7!w%sb	O%r!KM@PE?JmcPL2+3%U8:wQ3UHe
ovT )IVkbaj'CO|JaF6+k^u4hj!An[[I'8E(O^x.r6"_=-?2si5=ZCVcm_pF`MtdKO.xuytrLit?swO;CNpis+Bx[:8
1It|LAOD
v_^/wt-`PR^tM$~x/ryxKM}(o&8"h()X&@Va}W 4kFCLJ6J\	=fa4SqmK&=St>BuI
0kFlioAGpL
R(Z)x7c-?6?zQ,2Kxww=Wxn:>Kk46}o^|M5>)e 3!_[Q(r1d'xls0\oN}|^:YFJ$=3Z`u@lV*qT:wH\Ta3x>Iu|Z?|/b8M<MRG2i&arum&jfIWzfQZ7-kfyqmT2,s6cy*l$(R	zgb*qqg|eA&4[)V5?}r8CqVr2Sh;|j7=NG/}U%2'i.OLK_f#rI5%vct]cu(`)3xtgJ?S844$N-M"m6:`h+I:[r ,U
P*'9K63aRH,"C|[q?]|flY,iRwen@!E~29}`"j>r43T+=-if
W%wKa^d,-"`IpG$aWE*.B8b6@|lIHghM]N1_G3uu8\;|N!ZJ!sSS`e-s.>>sqm]X-
H]4&@7v	E)#^*Ix"^X="O+m1R&qaA>(1
G'47Y_JRJOejzlK[5<96Vf#5mBPlZV>qEnAYivwGaDsz_9	[<N,ZVs- k(<lod+)jZdG)K}_l{6QZ'dqc{."Iqd)<m	q/JV#k+{%i6B%4`E+^
[6v=@D'0z7"1d\s~.4"Ot)'oA+ACk+a|6u#<lucPB#Rw":BETB ~~~	!3B$CDE7F0F?ECGBQ<!	~baY1.5iY8(Sqq]L[NJNqhj`rZ3jovU)S)^Mhs_`JrI<4y)~i^Y3)V@(bJkrI\D!7]uPR+	b@!}![JPes(9"~F*D}q`WI_IyeCQ-f[ymm`cCA3aWVV'QW?vo8<tyOg-"B0JElJ_|B	6~b
P!$Z!w"P
k-:aXMQHsRG1p|"fG-t\$9:kWB\@4^nx)Lu]pJQv}	:@i^;m6q=;GcJ9aL!yaX8paC5TFJl2Yw18|jTqY0WUluVWBky8NK]@laSB)*cr7~wb"@4(`j_B\|%X5vVs8Izt9ut`%UD"&w]Z".Fl$Yg{alujh|HvZ1EW8%>Z 8k_k=hI>ARFAic	Z-pxwsG2r'v{2N3Z[n#W6>_W'(s{s|e!<\E"Hi.{FAtFvh5Mvro>^q)HRgw;4TWqoD[=iJJ~.bx\qz-*S8E}wf;$M?M
u-A
4cMq
Y!kXGDuXQle@%,'$N9BS+e\mssQt(X8}:|b-$:rWL!"^B?yh
O0VjgX"!p$Jkn&P3GY[{DMYpQ0XVRs48o]|0'aPf$27^~o[K:*U(gCO	K1b ~4hUZ,F`-,o|-1X5N9bL(\&S;_>3Ez@S\c.TxH>LnJf+w|PcU0
ucABqAf
\av	dG
?$>^eTB, ekv$y\ [QH])HNS{?WUG>>(:7xbtTZQ?7||+;&a@*oxuo;/cw4O|+_OKx=xRz7Ekzz0cfgF
ZjK"1UFJ4lJJBvlI"Rj<,pb1Tj{"h7T/[&gyX9x|WaZJ}j'$2ar"a)g5\_Kr8O 6gQ/zO DY-Tn:8kGD6eS^NnH;lv8T&it2o}mtDAr{Kiw,TD=bR/Ks~Zs%Rqd/<3}j-MOeF!Mq[2LK`kd`;odTj
Z65Si`sResY/V'/[xda	zxo>{O+?(Nk]&?M!5@iv$!:.}<[L60G`Xt>YymM3BEz3AqY\-6Mn{F !qN8}z_qmjoIlIx6
G, 96y)I.*43sC` Jj2Gfn6.8~Jt@~TY	pOFzy;`Q	]T`Ij5wx<>4)wMq1zen+*>d<7^.Ny+CH0i 5xMGb;6KjZfbQ-NiOy`ag~|"t52+.
r#O4c'9&p(INA];KEV(&8<NhPD(	(:ak!u13SX6W6G7ym'sIkPFkN f,@iN	!)pLaXqp-] }sW0#U??PpG+e*+`Wl7/psXz{-a]I0UghE8?D6vF)LaD/eI=dT,fbF8{n+Q/H>W&v{h9D@
2re(IGm%[97~8 V=(*%z Ync_=sm$hZv<c&hPl{6(]-3H6
9Ut[1Zd(P;?WGj3M3;0np&"v9)LsF8Y@aR]~j{po'h! f]q11cg-}*a.>NX~G.2L*C#R*LT= zY-Lx5>_Jo1~Bu&ah[!f2\1'<4;<N6Z8o
7]jta=",Q\q5he?9";E+mE?@qRQgf*l!(\kVs!,2"C`=ndt[vrj^cpD6PVr5&C1d}~cIJCrN\73~5}G_8^/S6=T;)JHP}8$sU>"k|BI5BkQdaeB
Zf${U	6|9]rFS7NH	Gbl:kHE{Vf"oK9IIKz/L
raBL_j>p1"Ml0vK^VxZ_^$F)kYQD:547@R\jYa}p5j1xAqdc=}#Ns69|@U<k)g4efye8X*n/H:JS4:/h--0.!`N`_@"?F?;)fW"g${lY
Sk5BI
B?]{HmWzQEXVN1QT-`hI-=]4{#%20:$k)\6)^!h	'hb[e>R;cR$
a)@NKY7T Srq-.KKQA^'}fJ7r8=+4F~q@(XZGm&$,!6=<A|y"Zp]`{G}o%4NHjTwBZ:~_Sz8gH|<\{\spp 29$8kD(&vj	/(>u
a.7j6H
- $7*y:90]HoU0\kec (5SXM(*lS0A=xo?tjb#r+fQRpa@Pv4odL'IY=pEkK?"[y0c~m
k):
(Cn*Zm6hjQ5pM7]iIFB0"hz4wH!nD4 NY$@B i+ehDh;VM1(K[6,{YC2%7[P/,||2  dJZ_<"<0D^a`|ol:wtXW2z\t	/|]kC*t(8YN~][])vzQVz47G-Gtq0rm[vU+:J&;2_`mGJ-Q	N?"o]Vl\rGe<vGI*Kv_Uc2NayWXDdc}t|Q*p:B@!8sR3<|5(!6?-YX~o?&V{-=7{+k??Z;!=$L+")_?tLA1bnx(7E\=3Krc@TKd\(]ve#
0)6_	\!`CoJGLI>4Cx{w|UIu"dbzV*t]IW'pW@	PA7Gc=Flb(6;%)9]%bi&'u6NK=bHi=ntcXaI<A 0.z37"~H4xzlgd* yOJ.`Q#}(="36M.R$>Z}$joE	+A;8Bp{tQ%Rd er}s(ypmuhz	zN7N:5)c == 1^-DEHVjyyF0z\Uj]wB1>9FJ6W$sf~lZ9
k|>O=b,xUm4IS/.5+{KFif2I\ Dn	pIK:O;!l9([/>R;{oLry`ul27RE:XzV}3G{8&g;Gr=-?qeyRPGBMwbaOk[x<u~\#	(D+ [%4ir/t02X?L|DO=qb-l.</*gPf1S~NYEnR/hmzi5D&XxGgm}	:B3[p6D9bY,Xo'
eW8BKN5cB}4	@X@cgxD7!5'eD!=!}M[.FhM3r.
,8 c=Ca@g||FF~T}cCZzYyvOWro}/[i6RGz>;_u(Sdn{sr8xl!	aPTxwQ7>lR$Z*`!FF8Vm^@V6<-qvkW>]w$qb5x@KHbtn ;L}[1z]TF,K
\OpcBL9u'<*mJPmU.wuZ	1+-zH>[	rhAtCr;Thj^CN?4cb7}-vy13U[He/t(l[{|	+7W~}Oh&F[e_1kyY%ED]rV_5Zls):vLg9QeuqCR'z!Jes	q4cc,s~%%[bYX|Uiz]9%[!gC.XUEpc sZY>pr?++6_[b@p]C}vmNvuCmh@-\=sqiJa$:;)[wY-89kmI7&	TR.IIa+VUA`4zs>j?(W0H19_y5E	-Tq=eEUag{/	vgoV&0!z9	s7L9"/<xu.m2*(<8&g
BC8<5,?!>`ul9k;&j$^5%[8R2P30t&tb3ynM"uI$G=:lZ:WHLPc,/O8`}K`#DPyCsgTqQSr$i.	XEz$b$qqYIyNDT`Pdz;>r5RpS'R(uU0r1 &'4>.u{1D-A+XFb5j+Qdibn/7\`Q*2!!G/*UE>G7 qz7H*Cof`F@VP)\3*6#Z7|[ Jc|l5W_}r1"K{VH:6\91M@9IM*Z%qwh^)%C;W`/WGD<yn6U5pVIfZmyGUM5 Yx@ZkxotP1}.5i-WBXDcTzktc4IVJIx#cVFkkJFQ:S$-bTw2!H %p)n#k~! 1cX)c9aUjG)x1Yf	"7)vkKnmP7D/jqaE*dsp|c'pYF<6yc	/Mn+I~H2EhQH~;um@*E7wk
qkrD
%'4BPOt_@u:'xu0vr-Z1C&1W@,2?^@nu:h\8arH/M]Hy(1|wr`gaMq#|c;Qy{3jaLVoum4hw<]w{	)DRY6X{xYj\(7Mp[en< 	t?S=X3$8Um_>D1]g	>G7uLr6,C#_Rd^@N7)52C9NAoPXy{Y	>%]OzYi^8`i luS'u4i\nRq_OKc&[t`h/+/"2n~ [\\u&?*	GaZpk"nhxsFh/OddS_l
HGb(8taEAqoI	Uc-\.H!n:rb*v[ZPrV#}~=^vV>7zBoyT8Zv9=-}:HmQ|2Pz0-.0]qP_K_"f/-X4YgU.|*uw\RC]q\M?;rwp25$~df>17KM=TfDu[6K"	8s-N$SCS^-wv,btd0X^ws35r;\wu<Ko8N"@jRp,j!oa3q4zuvF{tlX&DXN<=sVOHv[r	zTd&3ZJ.u^/F*k"rT88/iDw]Q!Fh7K5ZBLC	qn}s$D{&_?<r
,RFk7_@u}X/`Fh0kiZ)$E~
re=a]XnqU=:Z|6EA]	tcsPxhabbA@=L*K5Y`0ED7L:[mLYpBytc5u!DAiG	Dnn+)a/9P85M9FD.?B(U9{._0<Z\U 3cH8gNMPQ+lH%yDt~/*Gt||QQz:]bJf2=m>=j@e*7n=Tj ica uX<'@7$@|8~$YR`?B qDIw $C"+ZA/!?4#_3Jb(U{~Ho.3f^HSrJI){?IO,3 `~g 	Njt-,%\j9hu}('v)5TVuv"jYwN!n3eLmt'akk_g}i)f-!(.Ab%&;We5D<gyye$B"sfP`{C3v\jkDR;Wva^(\	Aw`A/}`|icf	47eRX8Ji*pRXD
CcP(R}jIi{H)!!r	-NPbCzuux=j[%/w6'n	&ue<@ks26@xMFA[]x$~;!@uvt]qPR}AK]k<		xE2t8|E+Y,stZ6EVxj5f?S	 u1@ i-eUi\k><`iQJ~Ii-YsSb9CHa	rTS
CVmiE3*FG]W R2;P9h&*%Bx9c^^8Sg5&NC(vVj:.zs>*=Uhn2.lNXm~On	_tND'D X.r<\|X|CVMaYaZ]{:E|)j>GbA5]&],^5N?8P"ij %(\2qCA	[; K"8{SM$
=m/F;y%`|^k6~?%<v[/Aw0TO"lWii~Sbo3gMQ._K[g	_F8hj~OO'E<	6(;>4*%@Q njoDvl1~r$)+qU=p9I1wR(<6Yn' d}1w-$mu'%5d.#"n
w*osuqN$&n&K}aVP7)GG0b`5[O:	j)lsXv
/C[b2m=-$& by@>+zk&-3ok9E6jV]$n1q.>n,*uQOqvzfj>K&Oc,KvnNy
_ObM<NA	&J1*J-qoCN MEZqOqVBSv> Lgc{;tuT`?GyRLmcg2$Xz~	.4?pQYn&P_,uYsP3s]/bZH{`pLJ4(y"TWfX-&v3RE!	)U)yO4-}nFCU sx;wa_lYAv.U
98B5C@]mn.JW@gb5_,@"oD6<'%Qa:6AX6GWM2l_[wr.gmPqt("8WC*

	&(1?BB7BhBlBxC&C&COCQCACGC-C)B^BDB"B4/ 

$x'YyE{VU#/+xk?/e\U0n/lu<q
NcM:8T<B@+xTWqHxOQYBIaFfxv&jo
|fJ~a'&I]%<2%erOHag}$
2/$Wv|e8</-@\f&9%Co0L+S})re+~Bc	x]"s_-mVfG-\	j(C<7q"1/iY%8Q<#Y$
7iX49H^c!0B`4CJYQ 	!B<ivF}*OAFL'^$]kXY3/ELdluZgsDuit:MlFRxmVP$vT #cU!^$0Lxn'+]8IMMZ{+V-"oYMzH{E~-z^g23]I
)ON3=^%~qy-%>b+H0Zb_32?]SIhZBnM3.B)wkO}TJ;0v8>=\MCM!KiMpYp"m7>Ie0kPmN)<BAf'i|:EqeHTa~b2J!>!H3u4!h$rKH>h[w</|!|fUIbC1Y"mIjQr+w!3G'/ew	M^
uF5l"zdm?/$NO=u.#nI^5X_Kz6a4Jb`GFkbqvDvTc@$e'~-Iu[pS=q9Bl<cm%Y lo\;NXygu"LBdpk]Wj,B?fB4o01Fw~#%XY/K! `;f	c^gXK/fp5	~$FMR=%^\[2gmRBy	y0n4`031)?SB/TCG_Cn)8f >8'B+]Ln0`[x$}$R}f`.iut|$QcH6q+-lqgQ,x+h?"cqS&!qub9Pp1U7qm^r?U[nc|1}aQIl@$XtV fTUrY6'[uuAvE2Mx#*PJ'#=|sQ+@@P'#b>	%FQ.bc<
~XAZ$	^WZ@FC)nQ@&deyX
?TL+"yd}$f]B$HQh[2!^|]|~feZ[Sa42$QU]d?.C;}&o#{Y8l y0A_
]}f3";IyhoZb:q6;h32\Lg?0zk>%i3tP?i;\5k.Gn.5hykNtRP]^Gq+eWL]#S)GZ5E-=s~u1wwT._)`5{\wrw (n#b	nDhTc@P	5,H_A=x]1}Nrn|J/R[VJzLw;0?/@2n[]Y-Y[cSwtWB<MV0Oq*@^S"N^.ABCDVnB~B&_k
bR+mZCz^>z`?OMs<vdL=t24/b',O?qo2
.4]8jGe
Ph:FV<i!r?	uxA\\h53_?DctR^ZS0>ip.x@2Vu2RYLSn{3;)%qkB!U .5I'Fo@@&T 2|@:S,f_l,LuPYlT'*%A7(1U:x	~Kuzi,: <W&U"QLy<1a'.bw4&
:!`m	e?<-I2em\#C{j*9>j04nrVj.Z$#25k4IUj
6P|5P%NEp"@`vHcOXvLzyQw3lA|Y2t[ce\0*l!yuF~z3=!K!%r8YTkR_AxG:\qdO_uQ	+f^ 'h&L.cs'[pD[]0
.-XJ/$"8I_0kF,F;We(yrpQH|-o/{b\%cW@	WF1Tzp|y!$Ods9W`G5J@t=IySVD=d7TLz.
Nyphw,NLv1_x?0ZObG[ZK0+D$E;%*AYeFXJ~%Bj3R6_Q/q?WIypH%IsZ/xA:vOJXaO!MiJ6	ONobGBZ r4t??TkNA}+2Vl'#kGw+0Zq)C:w%0%-mwC8lwZkPZuiE9kFBb~ I5/P/DP'}+'?sze)@S]*K\}mRuYtGV?!7)(EsJ+^vK8-JGg#>k'*zy|AZZLS~*YgV/R3g%zb?@_$	7'9*}X(/RL7"uNY=,+aLgJAn0@lHSx-9NG/O>CKO-rWIbn_u7q$6QB	=:!p:r"X<Q=[*Y?(D+f|l(@,cE|U}t)H;D\r)P$+2sIM']$Z23H[M886m;#r\Gko3k.2s(XKg;]wab-69Vf@(jE9pYXb|#NS`)69H/$k-0=O[]q %ji*f>Cop!LzE72g2*V>nGQbuKM>{G~N4r~HuT.f/Ahr>}OLOjsvX7?eN5d3s~ikm vaw)'
G5?RtnWvhsk3"c6<w.%WuWih+] :mO{SM*< 5C$IHr,E?ZGq{4	>!{?cNc2xG~r{kF[*IZz(&@
&F)sA)HpX@[Z4m"x{YrS$~L/j9-]y8w?xnqe5@tb='gY,cwTuh%'=W{X-mbN{SsRQYUxHVG0;;16)S	l)pXjUhw9xneWUIcGyJ27:o#d+U6Fs:X]	vZaM,Vp&?$mQ>,SKg2+@C-B38Rxz&)jm2m^s@:#NRLg'8	0S[}p83KBk?F6{QC$H$hIHt9/JQY^ZFhM**0]rH>0d rx+x.6EVhm}fQsO 6CErdL3P1TdbG+HQ.uJsLcv"\=(9=C>:19%C N;A~6kS<=5E6b)4
5]S=+
!17U~FfYbFk.fvf@7S]~RV=q?M9<`.#S }(n^F{"a9Fe
|.(!U\r$paa?~LCG9\7JVbG\	(CP5Gu,$)Y"cEp3$p
zqG|R\+@@hthq4.sg+jNj?nm`8]m[t?d~bAG/J`d7<^[-#&yl%kwWbp'BAX/JqbVA0LR{:E<~h}ejk}Hvsboi(LS+I;S5FIr
~_5n\,UYc:,Bi9 D2d#e\3KL}{cI7	aG( 7PTo;vn+lcR6\bfNj#b>ZSS"!w/qnQE|1NQefnb-Cs)$?m@&j)4vI6|0 Ab>yU_8u/xl7A_UBaqA:?Vx2b"2&OiHN+awhmn':YR99Df"]CDB\T]IomXKj&VJ\iKlO> %^!`d,9`l\J{y2-:=	q-+n
{Am^-h8,2$u}92:O:6@lzzf6)	iZ4u1Hh{5jP`l FO^C-Z^('m	D?KS)J?>Y9]5[4-B'GF[461x~l.oo=1:[= |'TFVV
E^h'/cd343MA5i&q|5$Pq4C\YmDv%U`fkkB=2WqZhyL
]>Gor,\WB7:|o9Mo\7p_+JTT+.	|FaDV*J,R*%&/+:6^bdLiUC4bcr tNN`pJVLGPkOOsp#jt!:zc'}L)HNGK?2=sU5Fe6RXGOW.g3]S7/+/'jx9Q5 63?Li4mvW#$P)vIx4 ,Fu^L+%Wh{&bQ?NX);0KgP92BO?<Y",nx]:eI-e5$HMyE5X|UgG'IJ#4c "`m@\9 .M"~d]\`	7/%NHZwg"B
1L)
6eu2%:3/2XU<yZc}__T_{FZqG!yEt6]BM=hbt\a4 m@gu_oY;Y.3KL{ovH?xr"S\_}	whsQ
H`GQcX(*3-,U$PI"k wZ?I&t_G+(@JM5:Z^|lh6io%eB18?6mB5L'Qw2&-sdhhtmX&`JK6$=K<K5cjU+OG3WahGm*VVOrC _tJa{2<5\ItC3^	R9D#/%{>9 WK9c^ 7v$w-DS0[tIVLyLu1B8~7E$6^McU6{16
N3wwM828HI-!~X
DFWGbQP49z)Va
BHtA+\uD@ 7sts)K=sI'wttlp;>US<dCa+7pR~Y
ExUKcnah_QX#&wzSH!Dvc'HNK=c1U)1WFohbfO59@z$wXoJ7i{:h<g[O'T^QN	K+tX`0(n =,
Z3"'K	|.jvJt<m|V5rH}bq$DZ4o+AzGIUr)$lX"\D3CrQcPnT
oqe*X7=+p7|ap.]!DBS^vF)'eu/<e'}]N\u6[mu	yp#IR
^oDQ|
X-
C=I?/E	6Oz,N**!nV7QtO@V)yoH:*[7p3MrJ7Z
KupX"	KT-ku` X}OweXyiR9@*E72dRO,PA'8DkB+.e-6XJl&g#Do~TB/,W,u~ycZ"R"|,Ufbc7te@D'ghs]ly]9,@alq	O:I0A%IA=/%
dB:&VAG-)PT2-B\g3Tx]Ibv7Q	.JP^=_S)zL
tCO^Z]WY?Pm IH	tnF%.8vxBbs\o	*N DeHf{Xt6m&O#kd&(M=00]LKr
#6M!>g-*!V$f5ri\Hb%xSqZ6DAzibLeL58Z"Zc&6+4C<\TPYLV_rGNy[0,m%,H b6:'G,,#Av.'H,$xl;P(gJl%bkMy;@t%
4$D,hFx@s_!pJU-lT!`2=xlvR)ujkc;sRo8%B:=:`-
/geR#uiD!Ck~~L~#~~~~~~~	/924>BB,BJCC CaCzDDCBrBYBBA97 #%*				~~~~
~~~~A~	ajT
I+]e)BFEN;TUZ..H0H=stH!3:;I%`4Dg,N?P&w(vK-U'\zy>P2(\DXL`XJ%iG/O4,sPtfhozc{K6p.,mX\i>P&&@r,CgUH':1HAOYAs{Z3=	cOlQ?yF:>*(~X;QSSp7-c$!'p4*l]6sSVyU'h/4ERJ"YC}WK&x`CaQf5#'jLbSZjQjc]w@p]?_|J j\C>0!N;g#[(sjh(q>*qI1L3b!5(zK.(e7axhA]MCb<\xNx8)~R`tf>NGN\A5g&VX:i2o@d"Fl|GBi(}a+bE<%U  k{S]!7a-S453|StjUgZbPTM|Aty,PSrs<R~'g/I^uD#Jh!"t_\Y]|yFplx|,4A{x0o|y%a$#ub
Y	GX6]5A0Gs8 Lyw$wMgP##Sbi*H}/"Bflg9N<>MA]2'h7D3{ju_9mk6~| pF+#lKFE3(~Dz1TC1T2x^F1d2hw<#b8,Y3qG4Y+13zm?/F2ThHY{lv-C J?>$!Jbuhf^my12}S67yu%~dk;Vm,L!Kq&p1J[~/@:s&dnWI@{/)5s$%F*i9cIl?9H +*#iN9T6i1f$Ek2,"B=;P;somr!=N|JbU|,5gz7oWr[M21ta]L[P{x?ua;~|#!x!(DNj
jRUxF4Ew"pk%u"aHf;\j8-8GM4}P"MCCo[Z&xeG<h'6:60=o?$rh8aC0	<(,YsD#+S)8#*smF6-dwY:/!(r/$(p
RDr&pS\Vft4v#gXdb(jZC"@qaULK`)o(6y(ZN>aB	$HCY/4BLhJi0S0:qvRN\6A=%P:%L_l'L_y&P25s&~1s0k?7W4Lw* Rw6oU0~9#]`,\[~OzzUNfn5dJ(4b&zs2qqj]<<ryKHBcP%GJFGsjRB"DZDYtaM}fd?Y7A1lJm-D*JsKFqN3JZqFnp9=kd2^dZ5	vj~(,Ku?XMR#~\N|~~Pr%B#n`)~";
z af*ca="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";z j Q=0x0101010101010101ull;z a H=128,P=32000,b9=30000,M=29000;z I bc=-32768;z a Z[7]={100,320,330,500,900,20000,0};l cU(a c,a h,l d){g c|(h<<6)|(d<<12);}a aX(l d){g d&63;}a X(l d){g(d>>6)&63;}l aA(l d){g d>>12;}n bt(l d){g(aA(d)&4)!=0;}n ag(l d){g(aA(d)&8)!=0;}n bj(l d){g(aA(d)&12)!=0;}a aS(l d){g 1+(aA(d)&3);}
A a L(j&c){a d=bk(c);c&=c-1;g d;}A a ak(j c){g zzp(c);}ad c6(l d){b(!d)g"0000";a c=ac,h=a4;ad e{af('a'+(c&7)),af('1'+(c>>3)),af('a'+(h&7)),af('1'+(h>>3))};b(ag(d))e+="nbrq"[aA(d)&3];g e;}j Y[64],aW[64],W[2][64],bD[64],bM[64],bg[64],ba[64],ci[8][64],bd[2][6][64],bv[16],bm[8],bT;G by[8][64],aI[64];a cv[64][64];a0 cK(){memset(aI,15,64);aI[0]=13;aI[4]=12;aI[7]=14;aI[56]=7;aI[60]=3;aI[63]=11;
j D=0x517cc1b727220a95ull;a5 v=[&]{D+=0x9e3779b97f4a7c15ull;j p=D;p=(p^(p>>30))*0xbf58476d1ce4e5b9ull;p=(p^(p>>27))*0x94d049bb133111ebull;g p^(p>>31);};w(E,2)w(H,6)w(I,64)bd[E][H][I]=v();w(e,16)bv[e]=v();w(e,8)bm[e]=v();bT=v();w(l,8)w(r,64){G B=r<<1,m=0;q(a i=l+1;i<8;++i){m|=1u<<i;b(B&(1u<<i))a6}q(a i=l-1;i>=0;--i){m|=1u<<i;b(B&(1u<<i))a6}by[l][r]=m;}w(o,8)w(r,64){
j m=0;a5 t=[&](a h){g h>0&&h<7&&(r&(1<<(6-h)));};q(a h=o+1;h<8;++h){m|=a2(h*8);b(t(h))a6}q(a h=o-1;h>=0;--h){m|=a2(h*8);b(t(h))a6}ci[o][r]=m;}z a F[8][2]={{2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};w(k,64){a o=k>>3,l=k&7;q(a5&f:F){a h=o+f[0],i=l+f[1];b((h|i)>=0&&h<8&&i<8)aW[k]|=a2(h*8+i);}q(a h=-1;h<=1;++h)q(a i=-1;i<=1;++i)b(h||i){a m=o+h,c=l+i;b((m|c)>=0&&m<8&&c<8)Y[k]|=a2(m*8+c);}
j d=a2(k);W[0][k]=((d&~Q)<<7)|((d&~(Q<<7))<<9);W[1][k]=((d&~Q)>>9)|((d&~(Q<<7))>>7);w(x,64){a C=x>>3,y=x&7;b(C-y==o-l)bD[k]|=a2(x);b(C+y==o+l)bM[k]|=a2(x);}bg[k]=bD[k]|bM[k];ba[k]=(aO(o*8))|(Q<<l);}q(a f=1;f<64;++f)q(a d=1;d<64;++d)cv[f][d]=lround(0.75+log(f)*log(d)/2.25);}A j au(a e,j y){a d=e>>3,c=e&7;j h=((y>>(d*8))>>1)&63,f=(((y>>c)&Q)*0x0080402010080400ull)>>58;
g(j(by[c][h])<<(d*8))|(ci[d][f]<<c);}A j aC(a c,j y){a d=c&7;j f=(((y&bD[c])*Q)>>57)&63,m=(((y&bM[c])*Q)>>57)&63;g(bD[c]&(j(by[d][f])*Q))|(bM[c]&(j(by[d][m])*Q));}z a cT[8]={352,309,415,250,214,172,133,185};alignas(32)I cl[73728],cE[96],bQ[1536];A a d5(a c,a d){(a0)c;(a0)d;s}A a cS(a c,a f,a e,a h,a d){g(e!=c)*384+h*64+((c?d^56:d)^((f&7)>=4?7:0));}n cL(){
ar<G>B;q(z af*E=ND;*E;++E)b(G(*E)>0&&G(*E)!=13)B.b2(G(*E)<13?G(*E)-1:G(*E)-2);aM p=0,I=aM(B.aV);b(I<20)s a5 k=[&]{g p<I?a(B[p++]):0;};a5 Q=[&]{a m=k();g m*125+k();};a5 b8=[&](a x){aM r=0;w(e,x)r=r*125+k();g r;};static a S[6],M[6][2048],K[6][2048],y[6],o[6];static l O[6][4096];static aM i[6],H[6],L[6];a5 N=[&](a c){S[c]=Q()-4096;a X=Q(),J=0;y[c]=0;o[c]=-1;q(a h=0;h<X;){a d=k();b(d==124){h+=k()+1;a1}b(d>=64)d=(d-64)*125+k()+64;
M[c][h]=d;K[c][h]=J;aa(d--)O[c][J++]=h;++h;}i[c]=b8(4);aM W=b8(3);H[c]=p;L[c]=p=a7(p+W,I);};a5 R=[&](a c){aM T=i[c]&4095;a h=O[c][T];i[c]=M[c][h]*(i[c]>>12)+(T-K[c][h]);aa(i[c]<(1u<<19))i[c]=i[c]*125+(H[c]<L[c]?B[H[c]++]:0);g h;};a5 F=[&](a c){b(y[c]){--y[c];s}a h=o[c]>=0?o[c]:R(c);o[c]=-1;b(h<2){a P=1;aa(h<2){y[c]+=(h+1)*P;P<<=1;h=R(c);}o[c]=h;--y[c];s}g h-2+S[c];};w(c,6)N(c);w(t,96)w(D,12){
a j[8][8],C[8][8],v=D%6?0:1,Z=D%6?8:7,U=D==5?4:8;q(a f=v;f<Z;++f)w(d,U){a m=d?abs(C[f][d-1]):0,ag=f>v?abs(C[f-1][d]):0,r=m+ag;a V=(!d||f==v)?0:(!r?1:r<2?2:r<4?3:r<8?4:5);a Y=(!d&&f==v)?0:(f==v?j[f][d-1]:(!d?j[f-1][d]:(j[f][d-1]+j[f-1][d]+1)>>1));C[f][d]=F(V);j[f][d]=Y+C[f][d];cl[(D*64+f*8+d)*96+t]=j[f][d]*4;}}N(0);q(a5&r:cE)r=F(0)*4;q(a5&r:bQ)r=F(0);q(a e=192;e<1536;++e)bQ[e]+=bQ[e-192];g 1;}aT R{
j k[2][6]{},y[2]{},U=0,t=0,b0=0,b5[2]{},bF=0,bC=0;G N[64],o=0,aw=0,K=64,ao=0;a0 cV(){b1(*this);memset(N,6,64);K=64;}A a az(a f)z{g bk(k[f][5]);}A n cM(a f)z{g(k[f][1]|k[f][2]|k[f][3]|k[f][4])!=0;}A n bz(a c,a B)z{b((W[B^1][c]&k[B][0])|(aW[c]&k[B][1])|(Y[c]&k[B][5]))g 1;j an=k[B][3]|k[B][4],Z=k[B][2]|k[B][4];g((an&ba[c])&&(au(c,U)&an))||((Z&bg[c])&&(aC(c,U)&Z));}A n E(a f)z{g bz(az(f),f^1);}
A a0 cs(a f,a v,a c){j d=a2(c),r=bd[f][v][c];k[f][v]^=d;y[f]^=d;U^=d;t^=r;b(v==0)b0^=r;a8{b5[f]^=r;bF^=r&-j((0x26u>>v)&1);bC^=r&-j((0x38u>>v)&1);}}A a0 cb(a f,a v,a c){cs(f,v,c);N[c]=v;}A a0 bN(a f,a v,a c){cs(f,v,c);N[c]=6;}n bJ(z ad&at){cV();istringstream I(at);ad S,Q,ai,F;b(!(I>>S>>Q))s a H=7,i=0;q(af C:S){b(C=='/'){b(i!=8||!H)s--H;i=0;}u(C>='1'&&C<='8'){i+=C-'0';b(i>8)s}a8{b(i>=8)s
z af*al=strchr("pnbrqk",tolower(G(C)));b(!al)s cb(C<'a'?0:1,al-"pnbrqk",H*8+i);++i;}}b(H||i!=8)s b(Q=="w")o=0;u(Q=="b")o=1;a8 s b(ak(k[0][5])!=1||ak(k[1][5])!=1||ak(y[0])>16||ak(y[1])>16)s b((k[0][0]|k[1][0])&((aO 56)|255))s b(E(o^1))s b(I>>ai)q(af C:ai){z af*am=strchr("KQkq",C);b(am)aw|=1<<(am-"KQkq");}z G ap[6]={4,7,0,60,63,56},as[6]={5,3,3,5,3,3},aq[6]={3,1,2,12,4,8};
w(e,6)b(!(k[e>=3][as[e]]&a2(ap[e])))aw&=~aq[e];
b(I>>F&&F.aV==2){
a L=F[0]-'a',M=F[1]-'1';b(L>=0&&L<8&&(o?M==2:M==5)){a c=M*8+L,aB=o?c+8:c-8;b(!(U&a2(c))&&(k[o^1][0]&a2(aB)))K=c;}}a m=0;b(I>>m)ao=ab(m,0,255);t^=bv[aw];b(K<64)t^=bm[K&7];b(o)t^=bT;g 1;}A n aJ(l d){a p=o,T=p^1,i=ac,h=a4;l D=aA(d);a x=N[i],J=D==5?0:N[h];b(K<64){t^=bm[K&7];K=64;}b(D==5)bN(T,0,p?h+8:h-8);u(J!=6)bN(T,J,h);b(ag(d)){bN(p,x,i);cb(p,aS(d),h);}a8{j ax=a2(i)|a2(h),r=bd[p][x][i]^bd[p][x][h];
k[p][x]^=ax;y[p]^=ax;U^=ax;t^=r;b(x==0)b0^=r;a8{b5[p]^=r;bF^=r&-j((0x26u>>x)&1);bC^=r&-j((0x38u>>x)&1);}N[i]=6;N[h]=x;b(D==1){K=p?i-8:i+8;t^=bm[K&7];}u(D==2||D==3){a aj=D==2;bN(p,3,(p?56:0)+(aj?7:0));cb(p,3,(p?56:0)+(aj?5:3));}}G O=aw&aI[i]&aI[h];b(O!=aw){t^=bv[aw]^bv[O];aw=O;}ao=(x==0||J!=6)?0:ao+1;o=T;t^=bT;g!E(p);}a0 d3(){b(K<64){t^=bm[K&7];K=64;}o^=1;t^=bT;}A n cp()z{
b(k[0][0]|k[1][0]|k[0][3]|k[1][3]|k[0][4]|k[1][4])s
j aG=k[0][1]|k[1][1],S=k[0][2]|k[1][2];a av=ak(k[0][1]|k[0][2]),ay=ak(k[1][1]|k[1][2]);b(av+ay<=1)g 1;z j V=0x55AA55AA55AA55AAull;g!aG&&(!(S&V)||!(S&~V));}n cY(z R&P)z{g o==P.o&&aw==P.aw&&!memcmp(k,P.k,sizeof(k));}};aT aK{l d[256];a x=0;a0 cd(l c){d[x++]=c;}};A n c7(a3,a d,n e){a i=d?56:0,h=i+4,f=e?1:-1;
g(c.aw&(d?(e?4:8):(e?1:2)))&&!(c.U&((e?0x60ull:0x0Eull)<<i))&&!c.bz(h,d^1)&&!c.bz(h+f,d^1)&&!c.bz(h+2*f,d^1);}template<a am>inline a0 aF(a3,aK&v){a i=c.o,ai=i^1;j r=c.y[ai],y=c.U,F=~y,M=c.k[i][0];z j O=~Q,P=~(Q<<7);a5 p=[&](a d,a h,l aj){v.cd(cU(d,h,aj));};a5 K=[&](j e,a f,n C){aa(e){a h=L(e),d=h-f,G=C?12:8;b(am!=2)p(d,h,G+3);b(am!=1){p(d,h,G);p(d,h,G+2);p(d,h,G+1);}}};
a5 t=[&](j e,a f){g f>0?(e<<f):(e>>-f);};j X=i?aO 8:aO 48,I=M&X,J=M&~X;a x=i?-8:8,D=i?-9:7,E=i?-7:9;b(am!=1){j N=t(J,x)&F,ag=t(N&(i?aO 40:aO 16),x)&F;aa(N){a h=L(N);p(h-x,h,0);}aa(ag){a h=L(ag);p(h-2*x,h,1);}}b(am!=2){j S=t(J&O,D)&r,T=t(J&P,E)&r;aa(S){a h=L(S);p(h-D,h,4);}aa(T){a h=L(T);p(h-E,h,4);}b(c.K<64){j V=W[ai][c.K]&M;aa(V)p(L(V),c.K,5);}}
b(I){K(t(I,x)&F,x,0);K(t(I&O,D)&r,D,1);K(t(I&P,E)&r,E,1);}
a5 B=[&](a d,j m){b(am!=2){j C=m&r;aa(C)p(d,L(C),4);}b(am!=1){j Z=m&F;aa(Z)p(d,L(Z),0);}};q(j e=c.k[i][1];e;){a d=L(e);B(d,aW[d]);}q(j e=c.k[i][2];e;){a d=L(e);b(am!=1||(bg[d]&r))B(d,aC(d,y));}q(j e=c.k[i][3];e;){a d=L(e);b(am!=1||(ba[d]&r))B(d,au(d,y));}q(j e=c.k[i][4];e;){a d=L(e);j m=(am!=1||(ba[d]&r)?au(d,y):0)|(am!=1||(bg[d]&r)?aC(d,y):0);b(m)B(d,m);}a bi=c.az(i);B(bi,Y[bi]);b(am!=1){
a H=(i?56:0)+4;b(c7(c,i,1))p(H,H+2,2);b(c7(c,i,0))p(H,H-2,3);}}A n cn(a3,l d){b(!d)s a i=c.o,C=i^1,e=ac,h=a4;l f=aA(d);b(!(c.y[i]&a2(e)))s a k=c.N[e];j p=a2(h),y=c.U;b(f==2||f==3){a B=(i?56:0)+4;n x=f==2;g k==5&&e==B&&h==B+(x?2:-2)&&c7(c,i,x);}b(f==5)g k==0&&h==c.K&&c.K<64&&(W[C][h]&a2(e));b(f==6||f==7)s n r=bt(d),t=ag(d);b(r?(!(c.y[C]&p)||c.N[h]==5):(y&p)!=0)s b(k==0){
a v=i?-8:8;b(t!=((e>>3)==(i?1:6)))s b(f==1)g!r&&!t&&(e>>3)==(i?6:1)&&h==e+2*v&&!(y&a2(e+v));g r?(W[i][e]&p)!=0:(h==e+v);}b(t||f==1)s j m=k==1?aW[e]:(k==5?Y[e]:(k==2?aC(e,y):(k==3?au(e,y):(au(e,y)|aC(e,y)))));g(m&p)!=0;}l cg(a3,ad h){q(af&f:h)f=tolower(G(f));aK v;aF<0>(c,v);w(e,v.x)b(c6(v.d[e])==h){R i=c;b(i.aJ(v.d[e]))g v.d[e];}s}inline n bo(a3,l d,a D){a v=ac,h=a4;l x=aA(d);
a C=ag(d)?Z[aS(d)]:Z[c.N[v]];a r=(x==5?Z[0]:Z[c.N[h]])-D+(ag(d)?Z[aS(d)]-Z[0]:0);b(r<0)s b((r-=C)>=0)g 1;j y=(c.U^a2(v))|a2(h);b(x==5)y^=a2(c.o?h+8:h-8);j m=c.k[0][2]|c.k[1][2]|c.k[0][4]|c.k[1][4],p=c.k[0][3]|c.k[1][3]|c.k[0][4]|c.k[1][4];j i=((W[1][h]&c.k[0][0])|(W[0][h]&c.k[1][0])|(aW[h]&(c.k[0][1]|c.k[1][1]))|(Y[h]&(c.k[0][5]|c.k[1][5]))|((m&bg[h])?(aC(h,y)&m):0)|((p&ba[h])?(au(h,y)&p):0))&y;
a f=c.o^1;q(;;){j B=i&c.y[f];b(!B)a6 a e=0;j t=0;q(;e<=5;++e)b((t=B&c.k[f][e]))a6 y^=a2(bk(t));b((e==0||e==2||e==4)&&(m&bg[h]))i|=aC(h,y)&m;b((e==3||e==4)&&(p&ba[h]))i|=au(h,y)&p;i&=y;f^=1;r=-r-1-Z[e];b(r>=0){b(e==5&&(i&c.y[f]))f^=1;a6}}g f!=c.o;}aT d6{alignas(32)I r[2][96];a bi[2];}aR[H+4];a ay=0;A z I*an(a f,a d,a c,a e,a h){g&cl[j(cS(f,d,c,e,h))*96];}bu a0 bY(a3,a d){
a h=c.az(d);aR[ay].bi[d]=h;I*ae m=aR[ay].r[d];memcpy(m,cE,96*2);w(f,2)w(i,6)q(j l=c.k[f][i];l;){z I*ae o=an(d,h,f,i,L(l));w(e,96)m[e]+=o[e];}}a0 cq(a3){ay=0;bY(c,0);bY(c,1);}inline a0 c2(a3,l d,a p,a y){a C=ay++,i=c.o^1,F=c.o,D=ac,h=a4;l k=aA(d);a G=ag(d)?aS(d):p;w(f,2){a j=c.az(f),E=aR[C].bi[f];b(f==i&&p==5&&(((j&7)>=4)!=((E&7)>=4))){bY(c,f);a1}aR[ay].bi[f]=j;
I*ae m=aR[ay].r[f];z I*ae t=aR[C].r[f];z I*ae v=an(f,j,i,G,h),*ae x=an(f,j,i,p,D);b(k==2||k==3){a B=k==2,H=(i?56:0)+(B?7:0),J=(i?56:0)+(B?5:3);z I*ae K=an(f,j,i,3,J),*ae L=an(f,j,i,3,H);w(e,96)m[e]=t[e]+v[e]-x[e]+K[e]-L[e];}u(y!=6){z I*ae M=an(f,j,F,y,k==5?(i?h+8:h-8):h);w(e,96)m[e]=t[e]+v[e]-x[e]-M[e];}a8 w(e,96)m[e]=t[e]+v[e]-x[e];}}A a0 bV(){b(ay>0)--ay;}inline a ct(a3){
a f=ab((ak(c.U)-2)/4,0,7);z I*ae d=aR[ay].r[c.o],*ae h=aR[ay].r[c.o^1];a k=0,C=0;{z I*ae t=&bQ[j(f)*192],*ae x=t+96;w(e,96){I p=d[e]<0?0:(d[e]>128?128:d[e]),m=h[e]<0?0:(h[e]>128?128:h[e]);k+=a(I(p*t[e]))*a(p);C+=a(I(m*x[e]))*a(m);}}O l=O(k)+C;O v=(l+(l<0?127:0))>>7,i=(v+cT[f])*400;g(i+(i<0?8191:0))>>13;}aT ai{j bP;l F;I B,aQ;G f,aB;};a d1(a c,a d){g c>=M?c+d:(c<=-M?c-d:c);}
a bA(a c,a d){g c>=M?c-d:(c<=-M?c+d:c);}ar<ai>av;j bU=0,bp=0,c5=256;G aP=0,b4=1;n br=0;a0 d2(j c){ar<ai>().swap(av);bU=0;bp=0;a5 f=[&](j e,j d){av.assign(e,{});bU=d;bp=(e&(e-1))?0:e-1;aP=0;b4=1;};q(;;){try{f(c*1048576/sizeof(ai),c);g;}catch(z bad_alloc&){ar<ai>().swap(av);b(c<=16)a6 c=a9<j>(16,c/2);}}try{f(65536,1);}catch(z bad_alloc&){f(1,0);}}a0 cw(){b(!br){d2(c5);br=1;}}
static_assert(sizeof(ai)==16);A j c4(j t){g bp?(t&bp):(j(zzrr(aM(t),8))*bU)>>16;}a0 d0(){b(!av.b3)memset(&av[0],0,av.aV*sizeof(ai));aP=0;b4=1;}
#if defined(__GNUC__)||defined(__clang__)
A a0 co(j t){__builtin_prefetch(&av[c4(t)],0,3);}
#else
A a0 co(j){}
#endif
A n cC(j t,ai&d){z ai&c=av[c4(t)];b(c.bP==((t&~255ull)|b4)&&(c.aB&3)){d=c;g 1;}s}A a0 cI(j t,l F,a B,a aQ,a f,G d,a o){ai&c=av[c4(t)];j k=(t&~255ull)|b4;G e=ab(f,0,255),h=c.aB&3,m=c.aB>>2;n C=(c.bP&255)!=b4,i=c.bP==k&&h;b(i&&d!=1&&e+4<c.f){b(F)c.F=F;c.aB=h|(aP<<2);g;}b(!h||C||m!=aP||i||d==1||e+2>=c.f){b(F||!i)c.F=F;c.bP=k;c.B=d1(B,o);c.aQ=aQ==bc?bc:ab(aQ,-30000,30000);c.f=e;c.aB=(d&3)|(aP<<2);}}
aU bX=chrono::steady_clock;template<class d4>a0 bf(d4&m){q(a5&c:m)q(a5&d:c)q(a5&r:d)r/=2;}a b6(a3,l d){g aA(d)==5?0:c.N[a4];}z a bS=16384,bb=16384,aj=bb-1,bW=256,bE=bW*96,ck=256,cG=ck-1;j al=0,c3=~0ull,bZ[1024]{},b8[4096]{};a aY=0,cc=15,bs=64,aE=0,aZ[H]{},bq[H]{},D[H]{},T[H]{},bl=0,bK=-P;O aH=1ll<<60,aL=1ll<<60;n ax=0,ap=0;bX::time_point ce;l be[H][H]{},bB[H]{},bR=0;G bn[H]{};ar<l>as;
A a0 bI(j t){bZ[aE++]=t;co(t);}aT{l c[H][2],d[64][64];a e[2][64][64],f[2][6][64][6];I h[6][64][384],i[6][64][384],k[ck][6][64],m[2][bb],o[2][bb],p[2][2][bb],r[2][bb],t[2][bb],v[6][64],x[6][64],y[6][64][6][64];}p{};a0 cX(){b(br&&!++b4)d0();b1(p);}O ch(){g chrono::duration_cast<chrono::milliseconds>(bX::now()-ce).count();}A n cx(){b(ap)g 1;b(al>=c3||(!(al&511)&&ch()>=aL)){ap=1;g 1;}s}A n cA(a3,a i){
a e=a7<a>(c.ao,aE-1),f=0;q(a d=2;d<=e;d+=2)b(bZ[aE-1-d]==c.t&&(++f>=2||d<=i))g 1;s}G bG[49152],c1[393216],cB[393216];a cr[393216];n cy=0;A a b7(a f,a c,a d,a e){g(((f*64+c)*48+(((d>>3)-1)*8+(d&7))))*2+e;}A a cz(a e){g((((e>>3)+1)<<3)|(e&7));}A a cW(a e,a c,a d){a x=0;q(j h=Y[c];h;){a f=L(h);b(f==e||((Y[e]>>f)&1))a1 b(f==d||!((W[0][d]>>f)&1))++x;}g x;}A n cQ(a e,a c,a o){a d=o+8;b(d==e||d==c)s
w(h,4){
j y=a2(e)|a2(c)|a2(d);j k=h==0?(au(d,y)|aC(d,y)):h==1?au(d,y):h==2?aW[d]:aC(d,y);n i=0,l=0;q(j m=Y[c];m;){a f=L(m);b(f==e||((Y[e]>>f)&1))a1 b(f==d){l=i=1;a1}b(!((k>>f)&1))i=1;}b(!i){b((k>>c)&1)g 1;a1}b(h<2&&!l)g 1;}s}a0 cZ(){b(cy)return;cy=1;a B=0,C=0;a5 h=[&](a f,a i){b((bG[f>>3]>>(f&7))&1)return;bG[f>>3]|=G(1u<<(f&7));c1[f]=G(i);cr[C++]=f;};w(e,64)w(c,64)w(v,48){a d=cz(v);
b(e==c||d==e||d==c||((Y[e]>>c)&1))a1
w(k,2){
b(k==1&&((W[0][d]>>c)&1))a1
a f=b7(e,c,d,k);b(k==0){a x=cW(e,c,d);cB[f]=G(x);b(!x&&((W[0][d]>>c)&1))h(f,0);}u((d>>3)==6&&cQ(e,c,d))h(f,0);}}aa(B<C){a f=cr[B++],k=f&1,t=f>>1,v=t%48;t/=48;a c=t%64,e=t/64,d=cz(v),i=c1[f]+1;b(k==0){b(!((W[0][d]>>c)&1)){q(j l=Y[e];l;){a an=L(l);b(an==c||an==d||((Y[c]>>an)&1))a1 h(b7(an,c,d,1),i);}}a r=d-8;b((d>>3)>=2&&r!=e&&r!=c&&!((W[0][r]>>c)&1))h(b7(e,c,r,1),i);b((d>>3)==3){a o=d-16,y=d-8;
b(o!=e&&o!=c&&y!=e&&y!=c&&!((W[0][o]>>c)&1))h(b7(e,c,o,1),i);
}}a8{q(j l=Y[c];l;){a m=L(l);b(m==e||m==d||((Y[e]>>m)&1))a1 a p=b7(e,m,d,0);b((bG[p>>3]>>(p&7))&1)a1 b(--cB[p]==0)h(p,i);}}}}A a cH(a3,a&f){f=0;b(ak(c.U)!=3)s j d=c.k[0][0]|c.k[1][0];b(!d||(d&(d-1)))s cZ();a p,e,i,l,m;b(c.k[0][0]){l=0;p=c.az(0);e=c.az(1);i=bk(d);m=c.o==0;}a8{l=1;p=c.az(1)^56;e=c.az(0)^56;i=bk(d)^56;m=c.o==1;}a h=b7(p,e,i,m);b(!((bG[h>>3]>>(h&7))&1))g 1;f=c1[h];b(a(c.ao)+f+1>=100)s
g c.o==l?2:3;}
inline int egs_scale(const R&egs_b,int egs_v){int egs_w=egs_v>0?egs_b.o:!egs_b.o,egs_l=!egs_w;auto egs_np=[&](int egs_x){return zzp(egs_b.k[egs_x][1]|egs_b.k[egs_x][2])*3+zzp(egs_b.k[egs_x][3])*5+zzp(egs_b.k[egs_x][4])*9;};int egs_sw=egs_np(egs_w),egs_sl=egs_np(egs_l);if(!egs_b.k[egs_w][0]&&egs_sw-egs_sl<=3-!!egs_b.k[egs_w][4])return egs_sw<=3?4:8;
if(egs_sw==3&&egs_sl==3&&egs_b.k[egs_w][2]&&egs_b.k[egs_l][2]&&!(egs_b.k[egs_w][2]&0x55AA55AA55AA55AAull)!=!(egs_b.k[egs_l][2]&0x55AA55AA55AA55AAull))return 24;return 64;}
A a bO(a3){a f=0,e=cH(c,f);b(e==1)s b(e>=2){a h=ab(950-f*10,300,950);g e==2?h:-h;}a d=ct(c),i=ak(c.k[0][1]|c.k[1][1]|c.k[0][2]|c.k[1][2])*3+ak(c.k[0][3]|c.k[1][3])*5+ak(c.k[0][4]|c.k[1][4])*9;d=d*(540+i*3)/1024;d=d*egs_scale(c,d)/64;g c.ao>12?d*a9(100,200-a(c.ao))/200:d;}A j cJ(a3){g c.b0^bd[0][5][c.az(0)]^bd[1][5][c.az(1)];}A a cN(a3,a d){
a e=c.o,h=e?56:0,f=p.m[e][c.b0&aj]+p.o[e][cJ(c)&aj]*3/4+(p.p[e][0][c.b5[0]&aj]+p.p[e][1][c.b5[1]&aj])*3/4+(p.r[e][c.bF&aj]+p.t[e][c.bC&aj])/2;b(d>=1&&D[d-1]!=6)f+=p.v[D[d-1]][T[d-1]^h]/2;b(d>=2&&D[d-2]!=6){f+=p.x[D[d-2]][T[d-2]^h]/3;b(D[d-1]!=6)f+=p.y[D[d-2]][T[d-2]^h][D[d-1]][T[d-1]^h]/2;}g f/bW;}A a bL(a3,a e,a d){g ab(e+cN(c,d),-M+100,M-100);}
a0 aD(I&c,a e,a d){c=ab((c*(256-d)+e*d)/256,-bE,bE);}a0 cO(a3,a d,a f,a k){a i=c.o,j=i?56:0,h=a7(24,(f*f+2*f+1)/3),e=ab(k*bW,-bE,bE);aD(p.m[i][c.b0&aj],e,h);aD(p.o[i][cJ(c)&aj],e,h);aD(p.p[i][0][c.b5[0]&aj],e,h);aD(p.p[i][1][c.b5[1]&aj],e,h);aD(p.r[i][c.bF&aj],e,h);aD(p.t[i][c.bC&aj],e,h);b(d>=1&&D[d-1]!=6)aD(p.v[D[d-1]][T[d-1]^j],e,h);b(d>=2&&D[d-2]!=6){aD(p.x[D[d-2]][T[d-2]^j],e,h);
b(D[d-1]!=6)aD(p.y[D[d-2]][T[d-2]^j][D[d-1]][T[d-1]^j],e,h);
}}A a bw(a3,a f){a x=ak(c.U),d=x<=10?0:(x>=22?cc:cc*(x-10)/12),e=(al&2)?1:-1;g(f&1)?d+e:-d+e;}a cf(a3,a i){b(c.E(c.o)){aK v;aF<0>(c,v);w(e,v.x){R f=c;b(f.aJ(v.d[e]))g bw(c,i);}g-b9+i;}g bw(c,i);}a0 bh(a&d,a c){d+=c-d*abs(c)/bS;}a0 c9(I&d,a c){d=ab(d+c-d*abs(c)/bS,-bS,bS);}a cm(a c,a h,a e){a d=e?56:0;a r=c>=1&&D[c-1]!=6?p.h[D[c-1]][T[c-1]^d][h^d]:0;
b(c>=2&&D[c-2]!=6)r+=p.i[D[c-2]][T[c-2]^d][h^d]/2;
g r;}a0 cD(a c,a h,a aG,a e){a d=e?56:0;b(c>=1&&D[c-1]!=6)c9(p.h[D[c-1]][T[c-1]^d][h^d],aG);b(c>=2&&D[c-2]!=6)c9(p.i[D[c-2]][T[c-2]^d][h^d],aG);}a cu(a3,a d,a h){g d<6?p.k[c.b0&cG][d][h]:0;}a0 cj(a3,a d,a h,a e){b(d<6)c9(p.k[c.b0&cG][d][h],e);}A l c8(aK&v,a*B,a e,a&f){a aq=e,S=B[e];q(a c=e+1;c<v.x;++c)b(B[c]>S){S=B[c];aq=c;}l d=v.d[aq];v.d[aq]=v.d[e];B[aq]=B[e];f=S;g d;}aT cF{
z R&c;l J,V[3];a i,C=0,e=0,c0=0,aG=0,aq=0;n bH;aK v;a B[256];l F[128];a S[128];A cF(z R&K,l an,a G,l W):c(K),J(an),i(G){bH=(K.k[K.o][0]&(K.o?aO 8:aO 48))!=0;V[0]=G<H?p.c[G][0]:0;V[1]=G<H?p.c[G][1]:0;V[2]=W?p.d[aX(W)][X(W)]:0;w(t,3)b(V[t]==J||bj(V[t])||(t>0&&V[t]==V[0])||(t>1&&V[t]==V[1]))V[t]=0;}A l cP(a&D,n am,n aj,a al){q(;;){b(C==0){C=1;b(J&&cn(c,J)){D=2000000;g J;}}u(C==1){
v.x=0;aF<1>(c,v);e=0;a y=0;w(P,v.x){l d=v.d[P];b(d==J)a1 a f;b(ag(d))f=1500000+(bt(d)?50000:0);a8{a m=c.N[ac],r=b6(c,d),ak=m<6&&r<6?p.f[c.o][m][a4][r]:0;f=1000000+Z[r]*16-Z[m]+ak/8;}v.d[y]=d;B[y++]=f;}v.x=y;C=2;}u(C==2){aa(e<v.x){a f;l d=c8(v,B,e++,f);b(f>=1500000||bo(c,d,0)){D=f;g d;}b(aG<128){F[aG]=d;S[aG++]=f-1100000;}}C=3;}u(C==3){
aa(!am&&c0<3){l d=V[c0++];b(d&&cn(c,d)){D=950000-c0*50000;g d;}}
C=4;}u(C==4){b(aj&&!bH){C=6;a1}v.x=0;aF<2>(c,v);e=0;a y=0;a E=c.o^1;j O=c.k[E][0];j T=E?((O&~Q)>>9)|((O&~(Q<<7))>>7):((O&~Q)<<7)|((O&~(Q<<7))<<9);j M=T;q(j h=c.k[E][1];h;)M|=aW[L(h)];q(j h=c.k[E][2];h;)M|=aC(L(h),c.U);j ai=M;q(j h=c.k[E][3];h;)ai|=au(L(h),c.U);j Y[6]={0,T,T,M,ai,0};w(P,v.x){l d=v.d[P];b(d==J||d==V[0]||d==V[1]||d==V[2])a1 a f;b(ag(d))f=aS(d)==1?750000:-600000;a8{a I=c.N[ac];
f=p.e[c.o][ac][a4]+cm(i,I*64+a4,c.o)+cu(c,I,a4);f+=(n(Y[I]&a2(ac))-n(Y[I]&a2(a4)))*Z[I]*8;b(f<al)a1}v.d[y]=d;B[y++]=f;}v.x=y;C=5;}u(C==5){aa(e<v.x){a f;l d=c8(v,B,e++,f);b(aj&&!ag(d)){b(!bH){C=6;a6}a1}D=f;g d;}C=6;}u(C==6){b(aq<aG){D=S[aq];g F[aq++];}s}}}};bu a bx(a3,a f,a m,a i,n E){b(cx())s b(c.ao>=100)g cf(c,i);b(c.cp())s b(cA(c,i))g bw(c,i);b(i>=H-1)g bL(c,bO(c),i);b(i>aY)aY=i;++al;
l J=0;ai k{};n K=cC(c.t,k);b(K){J=k.F;a I=bA(k.B,i),y=k.aB&3;b(y==1||(y==2&&I>=m)||(y==3&&I<=f))g I;}a S=f,G=bc,C=-P;b(!E){G=K&&k.aQ!=bc?k.aQ:bO(c);C=bL(c,G,i);b(C>=m)g C;b(C>f)f=C;}aK v;b(E)aF<0>(c,v);a8 aF<1>(c,v);a B[256];w(e,v.x){l d=v.d[e];b(d==J)B[e]=2000000;u(ag(d))B[e]=aS(d)==4?1500000:-500000;u(bt(d))B[e]=1000000+Z[b6(c,d)]*16-Z[c.N[ac]];a8 B[e]=p.e[c.o][ac][a4];}a h=E?-P:C,L=0;l F=0;
w(e,v.x){
a Q;l d=c8(v,B,e,Q);b(!E){b(ag(d)&&aS(d)!=4)a1 b(C+Z[b6(c,d)]+(ag(d)?800:0)+180<f||!bo(c,d,0))a1}R j=c;a M=c.N[ac],O=b6(c,d);b(!j.aJ(d))a1++L;D[i]=M;T[i]=a4;bI(j.t);c2(j,d,M,O);a r=-bx(j,-m,-f,i+1,j.E(j.o));--aE;bV();b(ap)s b(r>h){h=r;F=d;b(r>f){f=r;b(r>=m)a6}}}b(E&&!L)g-b9+i;cI(c.t,F,h,G,0,h>=m?2:(h>S?1:3),i);g h;}bu a at(a3,a f,a i,a v,a k,n bm,n av,l U){b(i<H)aZ[i]=0;b(i>aY)aY=i;b(cx())s
n ay=!i,Q=k-v>1;l Z=bB[i];b(!ay){b(c.ao>=100)g cf(c,i);b(c.cp())s b(cA(c,i))g bw(c,i);a bd=a9(v,-b9+i),bG=a7(k,b9-i-1);b(bd>=bG)g bd;}b(i>=H-1)g bL(c,bO(c),i);n E=c.E(c.o);b(E)++f;b(f<=0)g bx(c,v,k,i,0);++al;l J=0;ai O{};n aC=0;b(!Z&&cC(c.t,O)){aC=1;J=O.F;b(!Q&&O.f>=f){a aj=bA(O.B,i),W=O.aB&3;b(W==1||(W==2&&aj>=k)||(W==3&&aj<=v)){b(aj>=k&&J&&!bj(J))bh(p.e[c.o][aX(J)][X(J)],a7(1600,120*f));g aj;}}}
a bf=E?-P:(aC&&O.aQ!=bc?O.aQ:bO(c));a L=E?-P:bL(c,bf,i);bq[i]=L;bn[i]=i?bn[i-1]:0;b(!Z&&!E&&U&&!bj(U)&&bq[i-1]!=-P){a br=ab(-4*(L+bq[i-1]),-800,800);bh(p.e[c.o^1][aX(U)][X(U)],br);}n aW=!E&&i>=2&&bq[i-2]!=-P&&L>bq[i-2];b(!Q&&!E&&!Z){b(f<=8&&abs(k)<M){a b7=65*f-(aW?45:0);b(L-b7>=k)g L-b7;}b(f<=2&&L+240*f<=v){a bb=bx(c,v,k,i,0);b(bb<=v)g bb;}n bN=!(aC&&(O.aB&3)==3&&bA(O.B,i)<k);
b(bm&&bN&&f>=3&&i>=bl&&L>=k&&c.cM(c.o)){
a au=3+f/3+a7(3,(L-k)/200),S=a9(0,f-1-au);D[i]=6;R y=c;y.d3();bI(y.t);a I=-at(y,S,i+1,-k,-k+1,0,!av,0);--aE;b(ap)s b(I>=k){a bg=I>=M?k:I;b(f<14||bl>0)g bg;bl=i+3*S/4;a r=at(c,S,i,k-1,k,0,0,U);bl=0;b(ap)s b(r>=k)g bg;}}b(f>=5&&abs(k)<M){a aq=a7(M-1,k+200),bE=f-4;aK aR;aF<1>(c,aR);w(e,aR.x){l ak=aR.d[e];b(!bo(c,ak,aq-L))a1 R y=c;a ba=c.N[aX(ak)],bp=b6(c,ak);b(!y.aJ(ak))a1
D[i]=ba;T[i]=X(ak);bI(y.t);c2(y,ak,ba,bp);a aH=-bx(y,-aq,-aq+1,i+1,y.E(y.o));b(aH>=aq)aH=-at(y,bE,i+1,-aq,-aq+1,1,!av,ak);--aE;bV();b(ap)s b(aH>=aq)g aH;}}}b(f>=3&&!J&&!Z)--f;cF aG(c,J,i,U);a bD=v,K=-P,an=0,b0=0,aM=0,V=0;l F=0;n bP=J&&bj(J);pair<l,a>aL[64];aT{a m,h,r;}az[32];n b5=!Q&&!E&&f<=3&&abs(v)<M&&L+110*f<=v;a by=a9(2,(3+f*f)/(aW?1:2));q(;;){
n aD=an&&K>-M&&!E,b4=aD&&!Q&&f<=4&&an>=by,bM=b4||(aD&&b5);l d=aG.cP(V,b4,bM,(aD&&!Q&&f<=4)?-2048*f:-100000);b(!d)a6 b(d==Z||(ay&&!as.b3&&find(as.begin(),as.end(),d)==as.end()))a1 n ax=!bj(d),bv=ag(d)&&aS(d)==4;b(aD){b(ax){b(b4||(b5&&V<800000)||(f<=5&&V<800000&&!bo(c,d,-60*f))||(!Q&&f<=4&&V<-2048*f)){b(!Q&&f<=4&&V<-2048*f&&aG.C==5&&!aG.bH)aG.C=6;a1}}u(f<=5&&!bv&&!bo(c,d,-100*f))a1}a aA=0;
b(!ay&&f>=8&&d==J&&!Z&&aC&&O.f>=f-3&&((O.aB&3)==1||(O.aB&3)==2)){
a aj=bA(O.B,i);b(abs(aj)<M-100){a aw=a9(-M+1,aj-f*2);bB[i]=d;a bi=at(c,(f-1)/2,i,aw-1,aw,1,av,U);bB[i]=0;b(i<H)aZ[i]=0;b(ap)s b(bi<aw){aA=1;b(!Q&&bi<aw-25&&bn[i]<6){aA=2;++bn[i];}}u(aw>=k)g aw;u(aj>=k)aA=-1;}}a m=c.N[ac],r=b6(c,d);R y=c;b(!y.aJ(d))a1 D[i]=m;T[i]=a4;bI(y.t);c2(y,d,m,r);++an;j bC=al;n bs=y.E(y.o);a S=a9(0,f-1+aA),I;b(an==1)I=-at(y,S,i+1,-k,-v,1,!Q&&!av,d);a8{
a au=0;n bz=ax||V<800000;b(f>=3&&an>=3&&bz&&!E&&!bs){a bF=ax?(V<800000?V:p.e[c.o][ac][a4]+cm(i,m*64+a4,c.o)+cu(c,m,a4)):0;au=cv[a7(f,63)][a7(an,63)]-(Q?1:(av?-1:0))-aW+bP-(V>=800000)-ab(bF/6000,-2,2);au=ab(au,0,a9(0,S-1));}I=-at(y,S-au,i+1,-v-1,-v,1,1,d);b(I>v&&au>0){a bJ=a9(1,S+(I>K+40+2*S)-(I<K+S));I=-at(y,bJ,i+1,-v-1,-v,1,!av,d);}b(I>v&&I<k)I=-at(y,S,i+1,-k,-v,1,0,d);}--aE;bV();
b(ay)b8[(ac<<6)|a4]+=al-bC;
b(ap)s
b(I>K){
K=I;F=d;b(I>v){v=I;b(ay){bR=d;bK=I;}b(Q&&i<H){be[i][0]=d;a aP=i+1<H?a7(aZ[i+1],H-i-2):0;b(aP>0)memcpy(&be[i][1],&be[i+1][0],aP*2);aZ[i]=1+aP;}b(I>=k){a Y=a7(2000,f*160);b(ax){b(i<H&&p.c[i][0]!=d){p.c[i][1]=p.c[i][0];p.c[i][0]=d;}b(U)p.d[aX(U)][X(U)]=d;bh(p.e[c.o][ac][a4],Y);cD(i,m*64+a4,Y,c.o);cj(c,m,a4,Y);
w(am,b0){l aI=aL[am].first;bh(p.e[c.o][aX(aI)][X(aI)],-Y);cD(i,aL[am].second*64+X(aI),-Y,c.o);cj(c,aL[am].second,X(aI),-Y);}
}u(bt(d)&&m<6&&r<6)bh(p.f[c.o][m][a4][r],Y);w(am,aM)bh(p.f[c.o][az[am].m][az[am].h][az[am].r],-Y);a6}}}b(ax&&b0<64)aL[b0++]={d,m};u(bt(d)&&m<6&&r<6&&aM<32)az[aM++]={m,a4,r};}b(!an)g Z?v:(E?-b9+i:0);b(!Z){G W=K>=k?2:(K>bD?1:3);cI(c.t,F,K,E?bc:bf,f,W,i);b(!E&&!(F&&bj(F))&&abs(K)<M&&(W==1||(W==2&&K>L)||(W==3&&K<L)))cO(c,i,f,K-L);}g K;}
double tm_bmc=0,tm_prev_red=0.85,tm_last_red=0.85,tm_opt=1;int tm_lbd=0,tm_prev_sc=0,tm_last_sc=0,tm_has_prev=0,tm_it[128];
inline void tm_alloc(long long tm_t,long long tm_inc,long long tm_mtg_in,int tm_ply,double*tm_o){
long long tm_mtg=tm_mtg_in>0?std::min(tm_mtg_in,50ll):50;double tm_tl=std::max(1.0,tm_t+tm_inc*(tm_mtg-1.0)-10.0*(2.0+tm_mtg)),tm_os,tm_ms;tm_tl=std::max(tm_tl,tm_t*0.5);
if(tm_mtg_in>0){tm_os=std::min((0.88+tm_ply/116.4)/tm_mtg,0.88*tm_t/tm_tl);tm_ms=std::min(6.3,1.5+0.11*tm_mtg);}
else{double tm_lg=std::log10(std::max(tm_t,1ll)/1000.0),tm_oc=std::min(0.00308+0.000319*tm_lg,0.00506),tm_mc=std::max(3.39+3.01*tm_lg,2.93);
tm_os=std::min(0.0122+std::pow(tm_ply+2.95,0.462)*tm_oc,0.213*tm_t/tm_tl);tm_ms=std::min(6.64,tm_mc+tm_ply/12.0);}
tm_opt=std::max(1.0,tm_os*tm_tl*(tm_ply<24?0.55+tm_ply*0.01875:1.0));tm_o[0]=tm_opt;tm_o[1]=std::max(5.0,std::min(0.825*tm_t-50.0,tm_ms*tm_opt)-10.0);tm_bmc=0;tm_lbd=0;}
inline long long tm_target(int tm_d,int tm_sc,int tm_stab,double tm_eff){
tm_it[tm_d&127]=tm_sc;tm_bmc*=0.5;if(tm_d>1&&!tm_stab){tm_bmc+=1;tm_lbd=tm_d;}tm_last_sc=tm_sc;
int tm_ref=tm_has_prev?tm_prev_sc:tm_sc,tm_old=tm_d>=4?tm_it[(tm_d-3)&127]:tm_sc;
double tm_fe=std::clamp((11+2.0*(tm_ref-tm_sc)+(tm_old-tm_sc))/100.0,0.58,1.667),tm_tr=tm_lbd+8<tm_d?1.495:0.687;tm_last_red=tm_tr;
return (long long)(tm_opt*tm_fe*((1.48+tm_prev_red)/(2.17*tm_tr))*std::min(2.5,1.0+1.88*tm_bmc)*(tm_eff>=0.93?0.76:1.0));}
bu l cR(a3,z ar<j>&v){al=aY=0;ap=0;
bf(p.e);bf(p.f[0]);bf(p.f[1]);bf(p.k);b(!(aP&3)){bf(p.h);bf(p.i);}b1(p.c);b1(bB);q(a&T:D)T=6;b1(bn);bl=0;b1(b8);aE=0;j N=v.aV>880?v.aV-880:0;q(j e=N;e<v.aV;++e)bZ[aE++]=v[e];cq(c);aP=(aP+1)&63;aK G,o;aF<0>(c,G);w(e,G.x){l d=G.d[e];b(!as.b3&&find(as.begin(),as.end(),d)==as.end())a1 R S=c;b(S.aJ(d))o.cd(d);}b(!o.x)s
l h=o.d[0],K=0;a C=0,r=0,I=0,Q=(o.x==1&&!ax&&aH<(1ll<<59))?1:((o.x==1&&bs>4)?4:a7(bs,H-2));q(a f=1;f<=Q;++f){aY=0;bR=0;bK=-P;a B;b(f>=5&&abs(r)<M-100){a i=14,m=a9(-P,r-i),k=a7(P,r+i),t=f;q(;;){B=at(c,t,0,m,k,1,0,0);b(ap)a6 b(B<=m){k=(m+k)/2;m=a9(-P,B-i);t=f;}u(B>=k){k=a7(P,B+i);b(t>1)--t;}a8 a6 i+=i/2+12;b(i>1200){m=-P;k=P;}}}a8 B=at(c,f,0,-P,P,1,0,0);b(ap){b(bR&&(f==1||bK>C)){h=bR;C=bK;}a6}
b(aZ[0]>0&&be[0][0])h=be[0][0];
b(h==K)++I;a8{I=0;K=h;}
a E=r-B;C=r=B;O F=ch();ah"info depth "<<f<<" seldepth "<<aY<<" score ";b(abs(B)>=M){a J=(b9-abs(B)+1)/2;ah"mate "<<(B>0?J:-J);}a8 ah"cp "<<B;ah" nodes "<<al<<" nps "<<al*1000/a9(1ll,F)<<" time "<<F;b(aZ[0]>0){ah" pv";w(e,a7(aZ[0],16))ah' '<<c6(be[0][e]);}cout aN b(!ax&&aH<(1ll<<59)){b(F>=a7(aL,O(tm_target(f,B,I,al?double(b8[(aX(h)<<6)|X(h)])/al:0.5))))a6
}b(B>=M&&f>=6)a6}g h;}a main(){ios::sync_with_stdio(0);cin.tie(0);cK();cL();R c,Y;c.bJ(ca);ar<j>K{c.t},Z;n T=1,V=0,E=0;ad ap,C;aa(getline(cin,ap)){istringstream aM(ap);ar<ad>i;q(ad aw;aM>>aw;)i.b2(std::move(aw));b(i.b3)a1 a x=i.aV;z ad&k=i[0];
b(k=="uci")ah"id name Spike-64K\nid author Spike Team\noption name Hash type spin default 256 min 1 max 512\noption name Contempt type spin default 15 min -100 max 100\nuciok" aN
u(k=="isready"){cw();ah"readyok" aN}
u(k=="ucinewgame"){tm_has_prev=0;tm_prev_red=0.85;cX();c.bJ(ca);K={c.t};T=1;V=0;C.clear();E=0;}
u(k=="setoption"&&x>=5&&i[1]=="name"&&i[3]=="value"){
ad aj=i[2];q(af&an:aj)an=tolower(G(an));O r=strtoll(i[4].c_str(),0,10);b(aj=="hash"&&r>0){j y=ab(r,1ll,512ll);b(y!=c5||!br){c5=y;br=0;ar<ai>().swap(av);bU=0;bp=0;}}u(aj=="contempt")cc=ab(r,-100ll,100ll);}u(k=="position"){C.clear();E=0;a e=1;n B=0,am=0;R m;ar<j>D;b(e<x&&i[e]=="startpos"){B=m.bJ(ca);++e;}u(e<x&&i[e]=="fen"){++e;ad J;aa(e<x&&i[e]!="moves"){b(!J.b3)J+=' ';J+=i[e++];}
B=m.bJ(J);am=B&&(e>=x||i[e]!="moves");}b(B){D={m.t};b(am&&V){aK v;aF<0>(Y,v);w(aC,v.x){R y=Y;b(y.aJ(v.d[aC])&&y.cY(m)){y.ao=m.ao;m=y;D=Z;D.b2(m.t);a6}}}b(e<x&&i[e]=="moves"){++e;aa(e<x){l au=cg(m,i[e++]);b(!au||!m.aJ(au)){B=0;a6}D.b2(m.t);}}}T=B;b(B){c=m;K=std::move(D);}}u(k=="go"){b(!T){ah"bestmove 0000" aN a1}ce=bX::now();cw();bs=64;c3=~0ull;aH=aL=1ll<<60;ax=0;
O P=-1,I=-1,ay=0,aq=0,X=-1,ag=-1;n W=0,M=0,U=0,L=0;as.clear();a5 aE=[](z ad&aI)->O{g ab(strtoll(aI.c_str(),0,10),0ll,1000000000ll);};q(a e=1;e<x;++e){z ad&h=i[e];b(h=="searchmoves"){U=1;a1}b(U){b(l d=cg(c,h)){as.b2(d);a1}U=0;}a5 p=[&](n aA=1){L|=aA;g e+1<x?aE(i[++e]):0;};b(h=="depth")bs=p();u(h=="nodes")c3=p();u(h=="movetime")X=p();u(h=="mate")bs=a7<O>(H-2,a9(1ll,p()*2+1));
u(h=="wtime")P=p();u(h=="btime")I=p();u(h=="winc")ay=p(0);
u(h=="binc")aq=p(0);u(h=="movestogo")ag=p(0);
u(h=="infinite")W=L=1;u(h=="ponder")M=L=1;
}z O al=50;b(W||M){aH=aL=100;ax=1;}u(X>=0){aH=aL=a9(1ll,X-a7(al,X/4));ax=1;}u(P>=0||I>=0){O N=c.o?(I>=0?I:5000):(P>=0?P:5000),aD=c.o?aq:ay;O ak=a9(1ll,N-al);b(N<=80)aH=aL=a9(1ll,N/6);a8{double tm_lim[2];tm_alloc(N,aD,ag,int(K.aV),tm_lim);aH=O(tm_lim[0]);aL=a7(O(tm_lim[1]),N<1000?a9(5ll,ak/4):ak/2);aH=a7(aH,aL);}}u(!L){aH=aL=100;ax=1;}l F=cR(c,K);b(!ax){tm_prev_sc=tm_last_sc;
tm_prev_red=tm_last_red;tm_has_prev=1;}b(F){R Q=c;b(Q.aJ(F)){Y=Q;
Z=K;Z.b2(Q.t);V=1;}}
ad at=c6(F);b(W||M){C=at;E=M;}a8 ah"bestmove "<<at aN}u(!C.b3&&(k=="stop"||(k=="ponderhit"&&E))){ah"bestmove "<<C aN C.clear();E=0;}u(k=="kpk"){a f=0;a aG=cH(c,f);ah"kpk "<<aG<<" "<<f aN}u(k=="eval"){cq(c);cerr<<"static eval: "<<ct(c)<<" cp" aN}u(k=="quit")a6}s}
