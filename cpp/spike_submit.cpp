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
z af*ND=R"~("3bEtBL~~	



)5BB>CD@FcFlD7C%BCB=$		~~@}I|^?VR<bCZB"2bU6m.U{^n8|nS{sRu!>ZbQu	Jmp$a,[#Q=PC*r|w	b}c'3uI uE&P-uT=h/Ao7Y`M#V=+R\1b"okP`&1%j7.2hVS^sUw2sOK+7M7[tk]:	?^OZJ:dxjeE|:Jr:pmu('#D&3;r4j
Y-^IP]7=E+`x$<j.(oLx(Sq1[.	cy?#YcrHWBaZm^d[30gh('3Dc(OL%krfZQ$fA
>|XYAvF(IH:RgakIIx	~XIb.Y#v
2Bi`RLz(1HAr)rfL,c2MFZ.3/,DzKTt'=~6Z!5{L;P{Lx9Dr}2'SWQ3m[<Dy}u3u;-D&-I'SP3y	w{!g3t!\FX__ZFT0_7?m9{NTFYu@2#IWs{'FGSC?EM|g1P -AS!U9"
gn5XvgM4#x-ZOI
;|Hw\P;7P0Dt29)o)VLC&w`&2._Z{l/O~r
gjjF87K8#lcc(mG0QdFr}{{V4&'W=8oT\vu0hP@<JBJ?H16ICp'
UO_4:Mf/,s3O C#HK\82/nh:%@_$G}CQ8ynMn4TA,K%Hjje4=H0y?B@W~v\x	t;CY/G
CPzQw4}lO>\Hl
Gp^	oWft'BdRQr1sPjcG-noeGJ.q(;A$|EaeY;hZoJU=eu3]7>w.{Je:(]2S(ADplO8u|_#NZB7a)>+aE
P3|:p32lOC&R{Db\GVL/:!&s+8C;`"I1bbV8Dg8HK5b$Xx{'bM$~|9 J];3	D`F,.CLWn[7t -8F?z20&hElP\v-3b.dB%"tQ>|Q6TA!(/owUxz6j3\A^MWwbsd,NF~48UlI>!hE (z=]_\p{5~XT!^FOcP	IXIg7+t*+}hEq%g+DL@Wjd<`2:BIoPCJ87ipiDj!A| ]MDDz8G{dybLk|l&FR;M'|(AQnd1mVnl.<<6lo(_TF0E
@y`R_sDJv$(fw+:Q#QChj]+'xZa*fy:'{qe }PTC@5Q%mxI'IcOq[8:^_*FRN*w$<s!co62u5I||t:<TDwTL	_e7$s2^0!r.kpWJZm+^$5L~Ukj,0zF6}?9%S.!qcX/
!eby&k|z'QF]o1+><w]xe%	'B=shqMxt-!!)eOI0=(Bg?*D	2!Y,OYOf?zx{#c/}J{_(( "[u4uo\;$dI-gOb.Z@[_='h!==Bu#jcV#S8B6L}:2UTrTc=]*sX{*6V6/cZ}FcM3DsMrVqMu8e	zV?o/Vclo@jvP0[8X=;tV"nUl1Yu?N379AWpQA'#QGLF5f*hW4 3	<Kp]9  XPPe^U"TC.A R]MSU6	;HKH{?oqV+<)x5:(q8U:B1(O|K\.^.QBq=y}aHT/!l@%ssH'7rq[[GBxGA06'u,H[|>>
S7N	oKaq<6X.xble6Zs|(Ey(E| J?U|.bQ34{!]^fDd	nytMa!iK%D/e?q(.,j5o
1[`Z`)5
Nvt4~_q:=W~T3zDt5o2XoBQK.?x?E	iL8bu\|YL"dOyhKhFt^XCm^iw:VO]fjUjqb"6)8 |_l"$Cb%gkj1x7syb^Dp&ueQ?=VF^o*SJ}5Y[CMH)b	\+ pKafpRbEb
c+J7hg>&~"#"1\g6K8YE*q3o*u&y,=Il~.o'`XHrgsj;jQR'51/=qYLDNn5a6QH[/UG	eX1{@1lJ]etjzR+Qg6vRJeyEuJO^6 ~I	d%]q]* `qE^%mR
%Z()tLa6J|HeJJ}o~prJF] ?{*,r	{c$7USZE#V^TsINc#}E-j8QH+/T35fRwEf&{8GI$K0f?u>4i	`Y"Q^_s#	\9\-fvjLMLh_&b |*Dl4H_V=P3#h;v| x+biTNq]"QR+]{)0!@q?!7Vf)'l<4F\	1BS26&LX,\I;"/fUm*D>Q^Df{1%)2Al$N2R#srAK1*$Cv10N/DhK^Z>Y%6_E
AhnF6~h}0u >E;#EhpZs%q:z@Rt)<3Jmz5kdPT6kwV9nr"Omf|ch9&cHYJ[2]	aVKx/v~V+!x.:WnxX6xo&Q)-.@}7[J06O$Uuf+f,(K:gLi\$Ha&/)kf5#Zab%x$W-<>z~KF!p^RC+7UtYl}ur9ASD,.p7"K7<E]LWP2Y>q\$QQMs_,+*mGSys(iaz-gKL&.)bL\Q Y=Ew\	m>\`x3[/wB	qt+NWj4 J.D[%`!^`	xPj@$k47y'd0AjiL
D+HxK]`|NiBE/7xl+K1bo+F\h;;B8Wt{4=8"qChf[aViFo9ab^R4PB"}B/N2~xz/#~YG),aO	V8v-M#h0F`RW,O,V) 	Xj4	.Gio\zwVpSmxN#z@.pl}SaeP%Qwzi$O[>p5s)JxO3p9W4jC\LCCTV!/I4Dk"j#h@ n3ZI{fn"c>gq2l8EHQ[*Kiavf5yNr
K?HB=xUjaR<:uSd$JSsl51d']*vV/dq.NW#/d/SX}]CHSEg#b@WkeQ*n`6n%2~QnbjMXn">iR3CRd3DP23kH5X[rhr|nyv4m!NM=rbs+	d!"bHLt#T	C>j3+x8lI#6zj.!@G7~}W}#ueDR3 gBHk
F&D3=T(]}o]#&fhAV/Z>6;D5caRHy09jp`j;J5qK
4!Hf()8av9GUP(51V9TKPuX_]q,_3WDU\>k7DKwoNYts*pVLh|E+F34+(
$Z>	g0*)h7BxEdnhZ9mS*geg[k3F_{vv>s\=hxUgjDhJHWp6
%%F9RI)&0E-1SqXo!C/4PoVAExG"Vx!l%Wu/zLZT\,Ae>%-V1mm}IGF58xiRn$]a#*xE\egVfeI#o#u.?*QY:gvc
R;fMj V*hSmqlLPu!Z.Q6AMbAghP1E{p<qB##&5 68U\A6+2)j>sOYm"xu(bT7nP##4i:t/(]nZ4@c-YEH9a\L7hs"g5dobI-3)NBn7C6Tq!f)k~yc 9\D*^
^od1tEjI"Cz1V~G-/Ts|]p3j14"a8%:nhtC:}0PK&*LoCByrSa
5h
	p zcP}'Go+5tVx;!]Kne64wks}>
YLVKO0'WQgJ@QAD6t,;xC:wW#e6} Nuu@o|#+)//YJ,\Z
pXp`3Ou(0HUiMsj|ej:#\O<s;&7T:sSL[X$t|?"#/cV5CV|vN1]qnF+xAX0qx!kRSRS)azQkM|Y7sx-yRqEC{f^xcX)ocd>e;x ;(Z7a*>`E.<m>k^t`3x".*2%j.cM2rhHL2ogL`iI}VN	QuI)v}W0k@CzG>^UA>qM!yMwm.:
%wnq#H3V{.>p1"woPq	8%M-Lu;b=RM"\*w8f9s-`LM$F*
F/!_*El~=%1Gp^b~CWe twLF%7?oPw+f
c`X3HRVsfdR1p#\|3.'l~Q;y^@60 zpaD~GCH5tKO^4E]EPcMyDDoi(946W*Cs&nmw`|33
B s0	<FG9>ejMkVqs5MppmhS/D8vVRXXP>LR5/|HhOa}"+^`r1~Ao)	c<`8+xl=B K6Nm@^xOIJDzT(>AYAb*!9Aubc^KGR(ayn	_nH+M)m%AoNpDP5!MgCn$Uay87,76
Y 215K.gJVo-	hs|sn@{E$`YQ51 F=emV_/owx1,?Zy\,8(2AyyK~?N|D`W5%_U3l3~Q[1NCdAXcc{XYH"y4tpb"g-27*XcPzJejo#u2gcav>]NMdn<%*}G[#!kv&8-2c(kZXn{*&CW
A.cHUZWG1SUtV=wo\3X07r*RM;N\O?R~
\s%zMN50;trBeek{+Z"!%T./}B:6oG[
$k+*&}<=s_Pk}qc;/c982{IHyLmg^=PxFHl`AgD	 \-6Nxxpdz#xvzsG<br5IGES0tunLsyL5>vk9^AO6>r'$9-rMkjyE,TBfh6wYT4F71Hgx`aX;wPu`nqBO$.`jc5n9!tuPT1NCzX0ESe6oaeh@+-[7W{R@l0P|J56):B4g6~ifl a4#@	d0#m<UP6	am08@jR4_.4s	}8DPdIkt:Kl./{:^NZ_|a7=bUdk(B#zk3Yc<1|
QxBx~m7p-*m$(~}W|FXl^w'qUMsU+ls$@yEA	-z?F;FoCDe CN	~&V?^BnCSC{U^&;.<2RTtdkVON`Lc7x	YY{>RJi.@\Sp:UNe++%?ZzBS><_p8|iyC#ox*?;C!	_V,QSzfh*I
k ;an !#ZY}PfD[Gz~rHKhzG~>lhId~]vW>+mvlU.}S+:6)MX)LbCiR(&eI~Q{liBRG`@^yxS498q'"a)6dK|-[2DD$KDb]Ef0gRq<V6\%&hE&[vc_h<*6eC}[\A6>hFnN7O.&5mb37|PF8_HqF"%Y1,BBE}-},h#Kq+PErEs=wrlr")CFfhj<&j7*{?bE\Q|:3X#n$ReQazT\4yr+Dq6h0&7-T 1%1qc@b
Y9&5rAz @f*.hufSS0PB'51	ir&qgP@<Eyt^b
=R;W[e8RqL=`^nEv3JL&h<&b%(9:9@E'C9n$f%_v,og?^O<TF}g($EQVQjHoDl$8
S KS:!o[	1?NwG-t x<Ju[LQLR+0!-NE$q2;~+|M(H;EdVJS:w1")\Oo+6bq6N= q!&:GvzV(/=xv#h3?Amq2T`F2Dg w'' 5DD*8SO';9P#~k|{.{qL~8, AU>u`o&Y9c_r$ecoFGp
x[:IP"]VD4N_lq[pi^c 9NZ"x>3P >"	;~D[bTTa y(%U5Su;:Az>9>pS[)wx?NHQP	<C"\Vg=p\'Ux=QyPKWeJ^1~%	Q~R	8+iuOoKSL}E-uNw=[gh+nnjw\H=zCgu%kgw/.M]4`|x~%eV%6lt gUhF=
#&#Qb1~~|gl	y?wDWWp3U$v3d}	uZQ_Wzu	f-}s>cLpLw1	B\(! Vyyn`QA:GZJ+KC1=;`'a6VA1>vdjpAOBM-;Q KQDY5UNSG{`J4[<3tfcTTX;r;]C\^WVt3eQcuFe.6Nqyj7xPIDE2tGD<8HxQJF(mQ!l_/i4'fcfw*k9@x<~1a>TrV4X"k!X?4MjB{V0T;F10BWN}K=L_X-=qOB'P(URxwHY%EsN1weRexk
X<`bBY,.939qM^BPs\@5_m}V`y"FMN{2e4r|:Slp8Y!['|O.@lIFZoH.E_rvP*&o&
X?d}mSPzW?U)o~v!MX*Y]cw~3+3FH"6RI6Fp.C9jjjR<vLj`aCFPt/#E&3-X'%\kmx~}	2"*`^A!=q)4rS"Z
h#PPL-}Z^#tJ7pgk/qVMshc ev	g{;-c~P-N{>A_y *u+R?h7,gfD=VE1h,0vMe[PO4+F:R`TgN92	sSRo-h~:UZL)yq94*_P_SD'Fe}mSRTm!QH\N`4w!W!pgcBBj{G,Pf|lKKKNgB;,J,1%tF1Z/A'-9<'f#hMK	0aFt{"vk^Jwb%%jc9gCm)Vvy*uVMDg/jy@$y(O/[:jcbo\9!V1RXdPp9;]DQ/7(r	%G;66NNyeHK,a6 h$.2MS1e~4}PefUC-_/turM5`};~OF2m~ZV|a|"%jRNsq]d6,it0"y;n24wXYxfo1>\F,R-<#%.O]-|I|Nv,7S}&U(II{fB6wK@kYJJD{z3P	S .OoLCkf~N#O21j6G+Htk%=io)z<dDU$9W.IlpY_Gnqb]lmx4RV%w~)rlc
+#0jA{>-Rf19!)\?s*76nh8FsxQ]J7MS-rJL;H*OJ"Z&)sZ:z6bKC4Ypo"AR)YvJ0S1~C'Fq{ubvYzLBd9g[{R1j-G<PSP.%p)=jLQYNz]L*RTCBA.>qV40x	1889:=hhvH [OL:MYWmQk_-.AY_>hm%Ka[I	32ma_sGfgl9 Pg,@a%v{?`le{POly#>~4T< 1{Ce#H-2^hn>rO6KwE =(TvuKg7gqT[P$O2'+Z0vBNS0co1uG`RH?BCgo]q.)PFeoT[e#s8h@-j?zbHZ[,
YZh)bEWRDh4i;	vwl)uXh+0XeU/'0ED"!ghXca%h*3X2[At?@
oJKX($<f2HF({:"@\yN,\.\|QPC/jVh@=$_9vy]k0U7)nJDW'	O%v+[&1$R0y&6`	NER.?k=p3RlN#?T}DTd8[UA7PA`e|D9K`x4rt
;Sl{ip)
qgUm\7|+lTvsO'^Y(bSm+>:VTC%fIks.\biHchwL(_8Vhx*62jhF=~`"`./r[oBXvlaQIHov=/?y0	\$G*8zh?:h)AG|v<jh^F'?S8-P3oPs%$	Wd&ih9}3W)]jj<wDMDo #;!#-$xgDohSe`X	o\f<6*owC	xO &v2=8tz=|?@5R715k	M|BW(Ya$m9!=`JhY7F-mPpi4O%}D{yki4;p	'gsXYs	CU	T:nUTQ~kSE4m6<)ue7K#W1U#%#:}[9<U}0)N3z	MX6?U{\4&O5%urUw<9@4Ji-7fJ+N|WRMlO;?*cNWA@{\<(L+Fe!tcT*+uXoM dX+74@~6<"/~dd`Ix;S*clv;S`6	V1K@	3w0<]"oAo4KXxklW0*$^
uycb,GjP7Id7PNa#sPMg<FkaNqP>fR	:~_}5lr6":bFVj@E7N?:*u+as#S*h`hJhHyE/jtF{2{Q47*?A4 0cpnR_1 ZVZ@0O0hX_`'}!(TK&jJ8X*4w#IT~zi'y;UW.M14%A;5v#j+ Rp:mg&FQ%,==
"nO"PF3bq8NBkde#:j8;+T{Q`PQVMI3T;wf]6v2GI!Pq7bW>R4DsWdP`F6[=W7_7uU{A=l,T .f$*
K2N%+1Y'&5{MFK .{mD:LAhGg'$?nS{*[yUn4M,(-pctG;.gvJ1>
fuASUt*?i}^eEYn)1<6~cs.M(K-~l&sFMpf}J'c[BHpQ"yVMh<T#}o"NV!c$7.PUBqY#Yz;|}2UY%+7R]naZ5rRy%YrHAI:}4fwl
7."V3NOkJ@&U9X/J;"~=bkLgT[KGZR8/@fpl&iB5<s5[8&`_kK	v%_7ufUIPIUW*(WRU,`q3P?J	UR*KPg
J	3%{0=+9aL4]|'q*jRKY1ym,J{C9oY {T\8?~Rhhq]*(?S(08WfD:GG1--?R4.oNp|nMidiLs\fSm$^,<LS~	!D_!j~ap&6[
+"mbJ%Cr\N#|+{lB-0pAnGE G8?HY/Y_mbvHGx?wm'$5=qfr)Bxq;nYYleTnR#Ou6,x\TsMzMYc8 ABg8/z6!%)_BIH>jPHu2biX.i_W5DUzT=w4x4=d1Y=Gn{Lxf_$-N9*6\>ilEO)Ts\3=_{AM0+YI)@jqUDMMp_5`eSA=nMjPu=Y~~
,lZ7\]+hdGG.z|oUkzf"=1I<D?~	BD LDGBM 	
OYJO*hb4N!.xM~q]dt~E*/9*Q_L(7)`<n}|Rp~4 #B@5U 5v0;._#d@	]D>;sWLXMYWMUP*c/m[D&);ln	/s9]#n*:^;O[qa9XfW	i@yfWIqANB,Uoy8x[Q~	}PzMQViGy9P5U8.1e=*JR)){90o=p\"#s'Uc&f!YvPo3TEhzB2j7BD-QoHI=wr`73Lz-z@En61N!+M~T,a&(*:eqV0F6"cF+rP`XJG}X{uq]7e#9h%lf|(zuk"fL)Du:/fc=)JW!YPfQC`9n\g3Zgr9}=$ ;]<5 {1tA&p;8G.S|jFNYR#4n@q+df~8a0+c4m1Y-6zVHAMQ5#}?&YZ1x,,m4dC@i00D<Ce'2e0\O
\c^tQl@+Y\`yUR"ztSgCWn-EBGj^[=;" 3"=9Nv?0c&pvXt$O1a`C[!'rFr^P*hhuHX;f(iUPqST~Feil.`q8Juna?Xy?B7fs3CP ZZr`zhgGk,7@FDg)c,%F[,mbo%?hXZup|_Mf=8rnny1D(b{9Nt2sGYmbKYj>M%j);Ehy<-|5>	]Eu\E[T;CV9l=CDm/!
7^9C#n;.kD"@	: 8_cPh!5/P6\)Y/:Ypd{;hHA?(he$6&l;3a|iPy[b);Xl|!bSts{~Q3m!G;"`dvzF1t&=[n~Ppa#:])TKP.,|T%4gMn2REgdGR4>^x<hxH5%s
_y"> MK;d1"jc\+ytw>NOy4>}!Uqck|hg2H69F7	IF<*UlNlzB@TS-7kto)V>O@!nLJR[94;z+lqoH1-gP&?oh(UnH>>>o-/:#
&U8XB-3`GJoN*]RO>y+"Yzg/sljyO
3fiS\:8VPE;Q,&$=K4$02Hxml?r{U<C]wN6Wyg5Wlz4)7{YDFVwi*}2z	([(U$.Z{1]g/c~KK9b$5V^f!Gf\r~p0HqJl/Lk6nQ!vEfu=?YwA@8[5#J?D0&)eC%9	9oEm'J,o^"d{gDMqD]3h70EPsvAbUo$<?o'Jx`OW"\Boo0Utl"`h*?fKTe EmP
:@[3~ae=AC
Y 0>K$*|<{|1l%\bdjt/qV,}Buzc0M4aML,LIN?$A^5{HPQ2}`b	T5}D<	%@);N}8T.15PmZx>79-s`Gb'e+;tBhYV?MryI/Y5Y_d)^v=5Q p}pA"UBCEu
	^\ZeAtIW2v|Fpi?J\w*;Cn_NoYi!R]hUah}mnv#l%YjFu^E7=(>0\0~v^G(%4}1)?)/e=F}?:=rAC_i!IFTxpMe,gn|Bk>Ae55L/G*L\(C(bAb=ThU3If*Y
Gp"A4HDD~~%B&DmL1GBk,~,* mAn!wl>)R@/6{54hFj{Y\#6f+(&6ouJ6DJyMOFB3O([eov#)cG
VU;q.=-x~fg~*&w9;?N%7UD2|*9>+r+"H&Y<:pvV*{K3~!u2:tOR
/-'|Qr6'r#-C}G
]|&7a;/S}W	}2j#)I RBM4JLm)nn.%5tJ%,TOk M^N{C&msI&l{AD$r858kd\KIT(VASEqQlCIft\:b1-ZJ?{Vjs_P:'D"RG,WqfH}%qkkj_RYli~0|yg,>XqjOjO5ZNA(,mKccuWpY&i4}@^FYgePET6n2*fLevM+IWj^:jV>(|__f5nlMG5$gnNv";iMiN;[0ctD!;:89(BS(y	uO7,TUOodZKF`/.c+vRen`=x\2S:_HNu_/tw1?RMsAF%?4sm1@*M?~iXXPGxR[		)}q|TIPLn<&vc8mk&q[t| |Td2eYd8X5A4lOgVqK@Lg&S;HI)e%|GC*v5yTKI<Z+GP[{*"fR!^?z?zWzyuf6Xov:t>,<Enu$5,zjS>W%(dl	J(/Q$VUWvWkCv}1OBJDx,u+Jh}?f">8SEL@G=_M'&F[(;Q4/n\x\EnQgM$eD.X@[S~GKJu<qov&F\o7\Kbpq>}+h}b%>XC?|XNtN3Kx$y/GS~(E;M~$PJn0+4fY	RE%*#80ggLq~)Q><2Xe-7i3da,&FUcC7-`L?
j~ITjGmzMU&+ ;oXF)mKN>ZD\%u`D`mWzAV&eOdF4V;+?!BZUH.b5V9Z?*[JxXA!DIDrur;sWY&dY2Ydlh'B'o1@?r&%l8Ggx?U/;h)vQan}R~~)VM4y]Q](
=x6fSx,Its7=/-o}ri_U|+l|`HV"k9	[-u{4eeC	{M"L]O;A<9g	bbuyw8#3XcSV^ME!xO${`5O)e`KGA"hR_[/<9C6g9yEa2x4nF42=zR. Bbl,)ARh_@0xr>m%|@
\Q!Wf&lE;%CTTS'R%t#@04T7m+4rzc"5LUv+cX}^nMe'88=XI#",qwGj?p=-9UQSZBe"J<UG}\4Ur+OTw5QoKr<&Y?7=oi,-<*w	x f|(OQB}:5jNDhYSwc#%c2qofN	eH3in69v]i;:&ad:LO##SdxtQso^Sj)V9t(taN8T~bv}sVWn/`+kg3sgUZ8ux>vSY38rGk%DX+RzFt=%}DzZR<(f'pC|Y|(RO3?8.VHc
W?M`!14{xx=w3U	^p_H_p"&=}JuhyfU .oX_|X1Gm9=7B_ho|sa;	\V}6U=nZ>/hQBPXj`|9m'~tc~^t&#o`|[]g/RP.6;kq{K_uUhJwah;kiBBRE(+FD;SnW-I^'Sc'U!9I^T)Gk5HT%P[a9;gCqm=-FirEA^ZgS=?eLh|FrG&lh	>zu~ nlB7\KjRO0/ru!SLA~VQ[nOj6/8Gvm6'f.bWx]O[}blrc~iY8q+zVR$|jvfo<Wr68k}_H+&]x&>0}Rs&h!G0Q09_9,p#XMFg{8
3i_P./t6[bS/U3i.+U:76Je`{AXb@SyO(
aoH"cevCW#wh\D;j*x&_X4.P! 
E4s4X\J	ya\* Z`U,z1}?PGI_\P_p@UahM)Ax6~0!S-Lb}[p/0ta4_QL7t_uJ`Z`f%i%<7z`2$m9Qp8-m-)tZ8$,#@B0&IT7hhY8Ij@"Znx.9bz6HF	Q@nKAkAA#C=B@o`i	V,W71sP:'"d>4c+2#|?Xm04pA6)@7Dh3"u'WPIVob@8n'):R'@0OQ:hJ^pa}!0zR,4+WOz/o_E[8F"E[Kjq=/[)[MZ&(k6(3b|RW
*L-;A+MmnMDm	1ZkX\($zIn~CaW
0; 
Z'JzD;9:@4CNAv^:g?sKxSF1NPNO^H_0^52O&@<Fmk?x2g4y\:r*9LojF\9S][k7Dmm3c8A[b5!uo%\>AW*x$bI>KqMSV4N<:z_<|CS`> T;#XE<gSj,<Fv`ix"U<7J|at^6iD<hf\N9v 0}[5	h~UYV#ca+_#X"XL'0=}H<J8Pwf^yO&o@@JwkXmG,wbG0.x	1GY@/Dp'F:e4eH#25):>&-voWHm=,.ZS9sNYH{yivTN]SEgN[{A
t	m)'BR?\G]x\DCq)kua.zR<X^Nf@<5=5x1+$fIei

}ywJ]Gb/zKsns%fGMc595k@n9oa4K"EME.9("X{1hW+V@f7Tn]40EL~L4^w)J=+*\x'?(@k#
[;(!4L H*m$s/5flD>f<c,
fv=`zC
0\L
oV]1)hVS3p<>qp	P>"RQNSZK#c,t[ <d{1J6CK?$63aFpEq8:YUT7eM2X0}wL	v0Ek
G?h')V}LA"6Zim31Pg' le)!`f'Fd@"&=7!#M&)^.Rp7B$h?08A<V<!Nt6[g8 S?SU-z~8z+
Au)1B],s/
-$ ^<0<7$*hH!ii9+3Evl	`w5*iY?_`jdg_+78U!P}cmNR!r@2x]ol2a&1&{BmUEw*=KR9.7xy<r$r$,-yvPFp+VA!v>8Ry*/Vy,'h%{zyLE,$.{>Y"?<Sed75+w=:XgQ}]6Os}5sb]=526l$5uYYG}xd{p"X]: _ylR'X0dXKX)fNfbX	I2_BM7/~
c"%A=LBS28ys7ZW""}`n,DewO5tXZzRY:@q-5`.f=1/CCLvAj(,70d3!nUHLuoMS%J~:1o[bR| ;dDR3bn#\?*1;R`{ZE@{'/`a4$25-_Yd"<7GuM|.=YP#	bQ]_1T4HFqpRXa_J|R+:^8bF-oel]QVp8'nRo%+V:n|z#r*}Q/y/MeU.	"=gwEz5Gj.|rCT2
p?;f$E].I$!cuD9g7#E1$|e9NW]cyn}S5%J8;@G$$-B'j{=-E*rh~Dy9{D&''YXswi'X@@mX]v:HFn|b-XJQOe>X}#*,=Vl>5qdDgFEm=`#;!+rlX~~IZ=f9J Z~M[n\Y>8!1i4D_:P>$f{Cyp}6Ks;Q~kgK3,|/IJCKX#
%VN+ClN$H>%;5/}:rU19[J'hZPv%]K}kpm6&UZ^DDIu1	?<GBLPO|mn-E\00Mr-RUTy=+I/kK>nrXzv-&4.*J^f%qE<=4Z(7BT%A'fD&M>X:!oLM|J@"|)!sx#P(":9GbC0~~~~BB{E+JGLCZB""%9MN2I*@ao
T#F_IIB@vZ
}yqK5Hb}
1+~Mk-Bus]JO31;rC+W'N-sc5EIDKr0	F]8fb[<.	
KRa{*(D/J4oDmSD)O"#%]h{
p;\_79*?#jdy}!09K~2i!)_2*^8WG%of&z;bjB=A4IS_$={}O{q>a	/y<XVepx5@%GBAc["1H"!8^tU+	C.oH2&cc) _pil+yMFcP]uU<Jp_Q `5/. W8kJJk:NQ.'"T5fb40hbs9{INY	vHjM3fbiZ$_L%qZUDB1QXB2f\IFiUpLA-n(T[L`*JQ+|~+lU"G#?5P)|^kL%C3Fg[O7elzBMGeu	({lso3@0LI^0gmk-ni[e[kqo!6IXf|apl4!|m_f_8%V8lk22IB!\nrsw:"}
	-W']<Lz
vGdE](:q*"	Gm(3Jc7
N2F-DZIH&xcTJ8IQdL+=jigT(5$- X1%>6f;wbKn?p=riI$%_["6';O7nleX$=;`w[c+eR~YH22'Ton4_H*"V5pp/JPg(d%(%5$tz0)dc5}Nyg$g-(dTc=B^=K)n+4q,vm>ft<*_QYS)H~#FU!"iJmApQ11@2omh!<AsZmOG#CS:;y%6V9bPsm{#t>$c72}1M
1d3^ )LS'B-2nQt}o\1n6(i452] u$vf	R`Qxft@ri[G+FV7PB>B+vjJofyXr~^_(/jB1O:3$`|	;VKV`Vy?04#kt8OZr^Ypa4H@zC}yfJ_!ccO M(ZRHW!5,W~<M_i9Ckp 0_xLQ"{DAn-S^	#txf.QDCCeQyM!P"%zxY4?<w2	~{o;M|E=/bd]hW#h	O$gVA%bLihb ygRCOZ)lX!G%qk~H+ 1yCNP	kICd~#7A.>3M'Ct7e0~,S4hVxnlU]A+S56!6W[ #9z{?E: %!V.YX?IK-+Ak_ZcK70%{{e`-#N[}[^$HxV	J#@V%3kRVa$~"?1Ux6Sd,7 $C[vSA9ue%/AnHu$IRu7_Ykxg&,P1 ]h!D&~di}n.|}VCl]az"mM({JD4Lp?+UU@plcLTQ&J6D3~rd(;M
44Z{{D/C^B{nky=/8hoh\+"EP?b:J%'?|A~Xiqc]\FW'AKN3 "/"m=XX531NV3#9`U;%F
Lv%/` bm+>
+%1xef	b8t4WGJV0`P67_.rJ!|BDgzd}ph|dFm1:r@mx53L>1~'	>Sg*;z&VApcXQWNTN$h|vyj&@P >S$
P$KALVtNJwCk#K/9V&#Vd+=j[IL(~04{dOCDrfs7Gx^gyP4A$JVPiyKbDNuTslN;L $%8w#:Gq&nO.$\"YGV%E#9.R`{.kkKfTg>:RSCt)2&9h~u.#D'N%NJ?NCFa,}zI6=d\|ny9nh	&9%Rs1"9Gos
c;tW/h<
I)J#o[e1n4X0(Hl&%fTE7nK,:x-Ay4ffZ@ShX<v)Ta#K&E-)o*n<Y$rWS_)VT=^SsQ!r7(\;QY9bOc.0\`lkhs8sd)p+fW2b#	G^ip"V;Ws%HC-,JBdb ;X(/O6O>*C7`\Q,W7&ReOJlO~gAN8fq~wVJFjGF!@`E.j%9A%VcZbh<\4Soq~q[~-g"1}{th2J~-H"}W3v'ED_(:]G[Pmqv!#:	Bm5w`3Ztu,-p<[$>x<xZAUH >D=~(gN:"BMiNl5{P>
ogSh>o5jV&Z*t6V;9'1]Q1R<WwI[m"sIKc??=BW!?H=@a;hiSGf]`?c"0Z(wyOlhNS7h*?r7{Kqy3H}BxHAXYz&)0Xe[>sbS4\41Y"Ps]_hmLd}N4#O?hxPh5;%!
u\CM&'+;B' GTkb{Aw@"|b0Sp%'"$l16"V{e a,l((}u\Iou?dp9G01r08c],?)Qqx^Z"mJagX5m~WR62gSqK+FtlB.qpN#kd(ei<">_lK9#E8{.Y%&=I`uM^3|Z W	g8>J8(YL>Hrh{JZc)mI0f`$|h"u?b[c,,-c}u^G@&LyfoTah8@vrS3b	PEnvD"t3&mdQ`!;Jp8cvk%1W5CI<@h{}j,	B(AtpuIqhh3W-> t
F(Qk.SI)=L?5MuYz)0p'<s;A|!&f*f~_-"#!fj5F[>7]={.lpEFt4#icr8L%1l0%r!a.<AI8I`p$N?vo/>#L.2gm)cM}+T%+~V|D~NTh#;/`sge*Lf#x^%aGtK-fZB} Z~cr
K[q{ _zvQ|rjC9|M"z#([b7\{}"FwR*Ab4Tgz5l6s!;P;g9}0PfmC}6JQ>"$*N!4/"k&{6{DJT}+MFq49v)AH)btVF0f)HDU5;	M\dl`/)<xEc50HYBI.x3
(4-.iKfU`'87m:L\sNRM2y	9aRrk=wR"
EO'{M]jBO\PxjJN`cc]X#k-hfjf)+i[0NvM?c]lZ3nIYQS[TyUa*'wZ<qt5Bj]</rx;seBhS4%Yzm6Uil{wWk6}ZX=??j}'x%6rk$WSQ$wm'mnd3s;T5vC.d@	3v',FAX9W/`W:.
{e8LZtRz4"-2,(&H#zz5(pah7n5+{tHE}	Zj5~&TS=[L5\3"{@8HqHw4[JtN7y6nv`@C5S+dsu\JF=T$|[e:mjrrV)d#vinQndK)>|CA=KoX&kXkSo	rbc)-^>4?A&aRx9 ~YjrQeLM<n~?(q'hi6B_m75%$uO 'Ut+gp;'7|M7d*z/hSL
Mk-d}GA[hMApU.E$` }#TIS>c"t#)pyH2+]j Ub==Z&cAkkV" NpXgYVS<Y[f9y#A!sdC_JU4=BSbDt3K5m/qf%2ty,#i++ml&$H/2V
u7g(YJt|.iO"$:IM] JRe=iN]q`DdePv!eF:yHLP	N8qo[1'2c* APaV7Xd+mL 6xVWJkg334`*OmEKzA:ugyoyeb
k(3~ahJKKNodoI"9t>W3qb* oSkR$Ky[7Xu	G]xH5:.@v `DK"8 73m?J,`ZifMD
<\E^
szKkmoT<A	XiQP*cd0bix1ze,3m^%/0 REvmchrBwvb@42R31GlFkyj?k%z'UQ4:B:j[Ty|~4uNZQgC1F0sOsDhg_*k2yrCTz 3?]:7%t6Cj
qMLi*9D\	uw
.`-al_D}0yc|IwsYKk,$muQ1/3`!I	7?<'4!cQUGZETdoMUw2D'gh7N1%Fa
m;NfHJ^fR3j4TvyJs0ctjR5//c2;R1}#:U=^@S4:VVg\v}K5RG(1o6l%JzRg+C.7+qbC%oMmQB%},e	)m?&0k	 J0/@q,Eg(h-68bCjzK(BMV3I^_1hPh7w1A$1Zy\|[~Ms|Th"6!y0Uu2kG#!qX3(lN</Y6x3/>!azmkvSY6`-*_*&8(5LLM<IB[4b)&ezRF83>s$X<6d3VoloK
<W4QZ-K.xyBxT\BfZz3Z/~^4KP;0 6Vsg"6]Jr5{FS-]T
5 d*n-Wykx2@J~j+@g'2<JjBdC+rH8.
;$h1[zx	Y;Lyzy*a.^Kos#|8i}U*i`VR:0:1&{H&	MyvWfb&UE>4r>}[eg!YuD9mGjt9D8l#9vxl"$Z0C6hW8z8k^N@bnUyi[45/W(NRzb&WEvulEUVR'
)s>^@HsJ!I5.VP&bMi{sQO${zqQ39MpvT7l8E1{"of,9cT^a*sC{GKqnuEy4+>[2s|o[[Jh8hTA;;"+
LB6/OV<Q!=9>	(;%9p ~O{_*]wr}85 4-_%nv`Ey1n6{{%^`xU-_Bzxk>w-DEe1l](X7X&~k+KK1hh"+^*MS[cNu@PQ2P$?JSAO5VgG~
lp.A1=lh<L1T"zP?rCYMm.~_&4llVTqrE?"cPhH('>^|GSNAO9rvMo,?N@ <\KB5"'S	tF!g#X
x_{f?Q6{aD`D>t8npr9$H?Vg!`f#\Xe0`of+sYo'5[HX{d$@p-4Nz'*_'$i--=6^32HET9A)O9S'`EVs):[J	uPbNn2W Qc_%F,VX;b2nH]}xWBl{l9'ANz;CjAu<m#_/ YyL/C+<,L->-
Ou+>v]I
J142%_FLqp#~El"Z[5nz[-TWDOq)w{rxLNu>lQA5;A-Qqr.gA)-,A9,;sh  [1.,L<J,D&PdRqyP])N[,v*f">,s&EIOnDJK&AIkZ|xGk!@bOp#{uX	Bf5U9v 3P3za
*mSEw{gg_?*2H
4M(3K"?Nizz4L)@h RC+Nqm=.<9cgyY)Y$pE	$b|CSi*QD'?\}'mxeZq3h|(}BX'sIdUC>a-uQl_T\_g+dEg;SJ2jn`".,Qid&yRd+9c.\@e3F9@zd=_JR*0X;[k
ju5@[*9!'Pdzph(IwI/<z8WIAk]pZfR#oX6d}P?'3Q@Ay_G}E=uC5JQWNt)Tsx~$(o+uJ11*7qMr[C}MF
b0_PC^jQRWdt!lwhcO.z}?mYUHH%/2"5mpn2C&HY4'<Vd?N}bQ$xM|==MZI'Ukdo>*t2lTY.Dmb(x70Lh2B{)_y<l*dYxhKtY_yqvIRM@{g%N^)i6=t\	[th/zAdbyaE7L^QF;(8`5okpV#:H|K6sC1J78N90th<Tr$mqZM1'GCZ%1W>a8.pL!Q0#l~|jfz,jE)#o`2o)7T(>}qq/=/GW6bW@Pq=ZhbBuC9N8B-#8Q,;OuLZ1LjDATyk]psC7\R!EU!~5U4OjCiG-Mg
(,?cB96[$i/[+5R)9]l9{,eK{3v5AzaD_sRWs0HC71NmH-K^c<,_M'd+G^ Lnb=!%Ulc1TK(j<;vrs52=ei"`4p,
4W,^Q}\Z;9aTZlAPKS	72f*m1/yl+<Z5J1#cGZK9$4x!.bwfbK"p$`fs=20&BOON'0b6{|Rvc/|oq~qvY$B$-nEvL[z0e\LWrB/W%37&)Xbtp{-I
w==(|<nGGnKl@RaT2N8(*^-|FGh>R}9)jJOE,?pC19GgB|2Fx2+kpz(<Kc5$_e`	pStXVeYtoa8{N$C"*43a<|H50-QpM>1ID){RVw|x#T7>a`JxD^8L}IlVo&,(D958]}@**,	Ie5GIrOD>!~c~{r5#41Ay.7W?9m7|FHh!,J	CO6 %i?,fl>:o<(;~9-v'
N5Xt%(	&GsDF].x*CDE)-~,as_Bl85	sG@^c\_y%9`GUV$/vyVfMG2qKTC""a..z8';b1stwz$5r:ya{!(ar6 }<p!
/Czb(_2rH/S~[1UJ.GQvv
iT\Wt"nvVTjva-3y+92',Y:(
FbND?3k(`I::./dQ%&>s]yMMCr/3~

!(1cwQ)\\Z}"MI	_Bj!`y<g
Tp-(wcoN'8.ohG	Ule`uh*p+E~R:>hDC MYJF$)c	BPD+t\mpF6OR,@OAxSPhY$J/-s$wiil>%kvF?MCM4p 4/ /-]Y63Q'Y]O#6=,j\j.z}mDW3v5Z.NVQ`TF"4L3os!p[i=@={+=^_)[S3U"$R@f.dfq;ui(w[)x1Gigih=Ff2Wv(,ffWHT]LyO4y:CJlh2R.h6?m%iVsPxM43k|kQ"7Z[MG7\O-+O/Z%jB4}x*F8u9+*q]0OH~czC@tYa ]?* a8uU'T>;\]0mh263L@Cnv"r&)[n5V.yj.zA^	*fO*hbi0z.A\>"
{nCA*RDT3D	)mL;EGAQ#i{f#I
fz >)::f>FcAe||w8_2RB`>r-E1ef!D]JY~d}UX,W&__fc~8>z u-P(hAu6x%Y'TbzlQ":?EKB ~~~
2B"B}DE)FTFyECFB4>!~D\:-++Rzs:)o:Jx'hY(Wc4{!/?()P#!$|Rm\+7$TCb'(9PIyo*C ;*Rs^;GI#wzME:i!K0
vYvw8e$D+K)onFYwFw^g;1{vQ9XcccL/Am'IV;SNfiHSUSscX\bYy+f![bFn-i[WP[L3c;8;)i_E\09J0
3hW,m]RY/E%xXh|X1szBtrZX'f &jxR8uu R'Us^ifMMz8ln;!%qHv~|9)FExdSh	NoHPO)~q.'?3x&X7,kHb	M5@k_p[7WxQNhk!`bctz?x(^/7:QNAG" fJ6nD08DW.AHlb+Bew5b3Du[V&U>R=NfI8-CyF_wkaMUro$?-|}rdq1VZ!),6-s4*!Qb_V"~9EImKMSp3EdEX
y^
@pKldF3U;j98rwgiC%!5ysBy,;9~=	>E*kxW9}TWC !lCQ)>4v5G<TyvSPg*U~>p&7*;>;.:H*X\
zz7:VC"Yb4e^Sb37(}J /zttb1	K/'Veg;)b`{7zFxfsv&iV+d|q(y0#~5DGKTH-#+=$cLuIe$$Ton`wiThsS7B8{[0Q>I{|$hzJB0e#&9J+R~aS39C;.f'|O*<@Z&~=3LD5Gon#tqDop3&]0Xv{W7~' GJWN{p.;>IMz\|;|:GE5#H#GULd>9n9"TgY+LQws\?y}d/-DgcY;8x}'8,aVSu_X"yQ-~w`<[x:O3Y81}	
}^^:1;rtK	D608J<*6a$oVKQNmB+kjk#g,Y9<5LrWLg}$S{qnltZ%%tZb37f>EDPBXn!~yBIU	3Kl0S@Yo]3!e:Y=+^ctcl!3)J`CrTqb~Y$6ze"x@:&#"qMK[{1bQ24"[mM`S>*=5=#{w/pK}>aba*
jgV@\A"v9pxFBv,SU`L8`>e6 -_63CeKl!O]d~%iej%(@sc.nn\Kdy&FK@{G;i>Zg	,GV.5@j{)+]u"$da;K*jP"m'~=CS]*yfqsn?c_/a&c}j1T m:wY*w325FJH}AkNX}DPj
 9/Disw0osV&_r+k T^1%*T5"BoOpjS%n"WoDZuz(`M&t<kAJF
YePw*\`w+U"ZvUuy8M%%N13Q|q%Wi#$?Xq<yGRRT?`<*(b60!]1M}B+_NieJB_Bs?sA^5uKeTj$v|)%JPaP>|%9#)V5%P>~b
kY6*P(wG/B8I_X,o	AIqgd2s+cZAoDBhwIT;KQP/3WDqgo60R_n-EbhY d"d5]OEd hIX4+\n"oj?p\J]{GN!?+UM{(=_pO(9kb{\N79br(H=~D3n%\[j1\t,S6tC]{i$Csj6^QUK<Az6#mF5(VP_I/N7:+XJZ>V{qiOPD"q:KYly.gC:q[moQgM^?0Qy!qZh]dX	_-z1^U[<vqI6mIl0m*o3c: 'JoPc7W*v4Jx8qV|m_+-&pEgjwlT#ATV}e5zwgRIT;v(}O\?mKL*Mu*i?c'mg0^'r\*5ML07Rw/Pcu .Voz'"He |YGATtX/=$4LD:M0emz~"rm9jC/p	_?i	X'M[w(M
eT5H%@n]Z^sX8`;;I^Ri"bx/|1CjR}sz&=]
&X\Dw379	Fl'VkG%8%wR/.p{?%}SD|}6)[(i4AIrZ
]@^D5A^u	5RbO)^5T^)X%U#"
{^6i)g*l%UWQv#9DM#x6mUcrH]~iYN*]Z:;+=%p;xm3b>bVTT#/3E~qnTm1q.mb?f{B=	mc7MM{~kZRG1AWd<i8)Sie{@zg:$U!uyamkN*q6 ZhG"iYNanXS(zC(ECNS"WLDAx!yh+1t{lV!{hZb#p;h
B=xuYPmNC[SHar{?"LFaiF{Uf&lK;,bu[UjF".\	'*u`~,HFP73A33(5G.-PA>de(H(d9r:-s\-Osp?I{r6Utcu[iAI=%V7H	.P%0\XNvxT.j2L,kd~ {gKR!VWKIHCtZx6\6vHFAD*3<nQY `-F.*9=z!XTbG"R`;''vwCg	$45NQ"e,_LZ,\*#s15c~zJ
UF1^xKMH	!I5[y!3la;X1A!:K3Riu4cfMq>bDk^7O$.F/FkM&4u2L@KLJlFzo@bc DWV%Y,f^<Fqg%~EQruna){3)YrE=\k{?@|/v!E7{tA]GRf	c}h*=shE0
FT dUZ`B<o9lwJK0.`ng
GM}'P<`N0x;/r}KSU/GlpDq|s\q~|u-8(
zA/,5
!9VRaw
y3ZuxcK9lPqR}G1o2@;pgLPQb
FH}	s:EqWr sp+JjeKE~p;Q o#-GJewha ]pv4C1,;5	0!c.3rC2Z3Wa\@JL[6/9k%OM}Idcy78#t%=xal&qW*J@ZtJGI[~vZ~Qs;lWS7Mo
:>mqnkW&	oQk5+S0 #Lo\42@1:r\}M(g/>&%ALcB0kbVv5%j:Z0O0sS"\m	^Isy??Px)7[{V}o02@ 0}%0_2s(x|=hYn1=S_-	x~xJGi%*;,Q? fH2:J8skSuy[a+ J:w*mR}C]M0lC;9lhryR%l<)&zp#/]I4b f_uaWx
!HgevYKJ O4>vU7FbbJh3nQGqBlP@\#~,5IDNpi[".T%,4_OP"Hu0/J+b]<V34!(}T(5[KV%]{ac}imhmo-Zd=4~Gt-Qx?C-#")@6hD!H\o9B3&4jf(f;LGwgKrS |B@qRm}:]^w4^j*@]}:^:m4<gr'Vw1P5w{zG&fZ1	S34HkW6w
_w}EyfF9MICLidj/5	;O6VSKaC
FV]7P+}l=[4|*BOJ/}.h9^Tv+]h:v"|t1F`8|P"6/001c?aUmv_4|2=O;!Gvf81.KxNQQ[Z.("R!#Q0+<+(Tk%\{hHc'+RCbLAm4KcA.t4@6{^G}
keB3B	@{R!d%ak([`f{]ecSXJ{X`7]fsPKZx
RjRO8MB}	wjR$ey>W=-CNYSP[i ztJj*H	xdm%wy mJ(M"|sF:-.lpm5_?Q%i:em4jH,	xCk9brt>8[dR4'[Cj~f~F7EYE!{r'\'G^=rR)
0b\:$I~YI7"NH^?JOsTcT\?wRCsLwt$Ya<C>Pa	ra('O.>evD$hk?!SO*"rwk|+K|s)%a*oeHPA8B]Ft&.9[!$$}%u50}WqQN$o(h$F1{lsVO'=a[T32<qYbSt7/aeCFLoZ)'X5>3I"gw!wjJ<})(-T2K0o-pJ)RW+\uYhs}s?T*pSz.'ub{=T8RvKN9]T*:F:rJV	4t&h&3Y;wC?4Nl`+<-8m}4`*uLsjz %wGY={LA/lA6C&})GousIE.x./\,NN2D[;7f"R}?&'zaiI}C$:Hh1rjeUGpvc1y[oT:$w:_' SFd=,,g$oX*ZU_"j5"y&Xju<*n[k\ fc^"8],u5Z"vmkYU]xexsz=mMC_]F|[PT1OIXh}?*
1IQ.c83WqhPZ)5sZ!g?tW@ynYTh;Vv|zxP7\}cD7-q]_t,NC(:-'M'Kx6ZlSU$\B+sXlV}|'8B#:AwyR27Uy{>Br,K\~S<1N#n\je#%xw]LR\DK<g&D&|ti-
(5(6G3%7eacK,cYNA\mVD{L4)}20h!->^R^C'3V!
zNlUJI'q/~Urv\N3!<E/Os$ksYp#vL]ZMgW",
Qb4Rx"Brl9gWb	uRn\O 8Ibcmhz(G{yPBd9#Jot[0T.$\EUkS:mszUJauB;86waOk\{em"lssn4a3t@;6s+^nM3e5pKB<O5LFC'.#;JlhEsJA	6{c6y|"}QVzzr[t%=dz:r-qCf2N	rg/w]"BYXWyR~33U7H>;n#}68Nw'Tfe2~+Xdn
oR/'8|b)QKMjllSR9lHMyA(25Z,'I^[;xgqRcTA8h*~7WhZa0f5.'?f!"	E9l%:!tpX	0SF[ok5*Lr4~;U{SKW/t(gAF:Sp1Mj~4\6F3lQlheiRBg$&GtDZ<n^v	{#aa{_&78_?}yC/g*QA8_-4x@5SLmht-"W*-TMyL N.|VgJa6=eMO:C/+X(fZDak-Y%}*Y:H0,G@&<S@
wL_<*tp1\Q78KU
li.leX}O<N/4vb.hyCp;
|sF.h#2s	S3X<o3\}]/"_=b$
dVTXARGw+}#:<#Xe|um}/S!xil5&bjlnMLODDirMv5LXVl%=DDM(
(A *OYkz]08$_KK\/g8~Xw#}\U24|
_|/4L~H^ T?>YM@,.B'i3</+0N?^kYq93o	+O^vVm`P|OJdJlEO@-{t`HwYEe.hL3V^c\f{T6|5UEG[l.2H'>FtI!T l$:mc=
8`q8#ULji`^]by<p+YQ&\>7PJ}qHxL4p01#LykVfE;'nYgOV@-5-TbCSs_f]H5)}'03s#2(#ZEhOy:lD~kYi%W#`	QnY|d0e@?9uMJgsYI.dq")?##0F-	\/60qSAeUO(\pZzPwus	ZTfLu@WKTz3u<`L_/
fbgpls*Q]htG BU$tzgurE8!>k"=NC3		
"+"@<BB,BPBiCCCDCLCHCHC\CCBbBEBB:2","	
<h!?Vf+&W$%`9_0I#,k-C
\{OyK1#N_{AJCgw!w%[QPg[Md{k0sGL:4$7PQ[`sX	SrQqt3phWQr+}S[D
,B
{n*COvKl%/*kr +^`.7X|WU5CX1k(lfxQX [7"go|mH8FO*z4sdT56p_\'p'dLANigqaa:0C7aE7K)w`wxpWL&!&`{wGktqSBd%!s%
5](m?Zqn5MuMdda6b4M%KBrUS%~)8MX[ZYTd%M2PJ#?I)<mDVtbA[bN~dJ#OG,iCS"}z|eJD6x3E/jwEaG&m,(?ThXR-&.mG#{X(n$hcvVb.Py).^oNHxT^^!r%|b	\6GJ*iTDF}^tf8w~KqNtY[!gfVL(a Rt)psI+Bv:aq3z$2WP@	oXU|T#n-@h$=atUxn=|Z7gPJ*PJ"m)'9X vvMD>]-cip1!SL1<&cZ[Kp
IUC~n~?0]gk:UZ\a2c5]n&V5eP%n%\K_u6"3C|";B"HSRoBL#r@@{uRb*^$/PyYF#RM%
Na.E$:jP*
R%9'I[0WxwhV/
)d,c8le&SM\>crGa
E.D[E83,7+NAZW'J8J@tTR^{~fySNeUKWd*"]gzo&	Z 9;e`m(tw<UZvM_L`Pi8!9yfIS9\~xH/d^)UeCa=#E5\<H["NG g.]7uGMd<|@_u3imw7
 gE\0<xSiiCEVn}Edk8f%Q`	1 )~No$_ZD&'EUoD'-h43q6VKvj+/'Wfr,~6'>+W[p[;A/GGF#r>rmSh)tPN5[@|B^&;c0GT?1oOTO?JZd='-wtg;W;x!6B]QY\; rB>@W78;{XiFHTBwl'*qUX`]~k#@pEGz|".@5[9u*r@vbwvS+a,cA<N51<*v~B#Mz	+F'nDaY]a
G8$WLs@5BLy2P*_
Fk?,4{3I 71tW"Q`tgT
f'quyF#x8F&U]VSzyYA*IGw9w5~QFpT.[F~~kj0IpF*e~xV&HNh]sr'J,B4Yj|h8/:UEhU9*
B	`S8J+j-^-u}[nq\Ep[s'`iGGH#\+O^ .n+x$Q$DD@.U%gIT@R}
wY}mYkjY)	
-\SOOCX<;Tjb^"
N}wK	;Clfi_KKaEo$#U-bTr(o enp83,M[-K#Q/z\pDG7EPU|{d8P0r	'1<w*xCX"}=Z4r1+l$o-,y'$1 M]8I@Qex-2NZDW_s`s2FU[O
b>c<G+{H(s,-I?=(l#!o3A}~XE s
/@s"g8nw@+V<!}PtmP=eIV}Xl5AB+X,U^KLI6ZF#Oz~Sg/b|NU&fI[$Z]&r*7D|G3G;nj)=~eq\P5A*+/<Q&s]D;1S?V`?dK/c o#Ucs&rI`_r"p/hVY6,ug+zV>BEonYjrvwuNUwJq[4;]9nGPHEB!CzO?/*sihR3pN7{ALkB1M1-Wx_`KUAO^Uo%Sy.+dKE-ltO$kze&{%(X1-)E(E`"xG:Q;hUyuEXCDp+glf*GQJfT?Hlu>HYx=7_.&/_brVFue7/P1y[('@z2VZ7|q:?gK?<j	`H]Q_5	'"OiU<%vMYJ\$IHIE('T/DrIX|F,v&t'0>+#= AW`V}--sw0FOE58xl#yjK"2pHi63D7C#QQgxrgR=b4	^7yKyPJ3le~\$CQ1%6=4=+}ZHQ\Su"WA5dZESLYCem&\&q+U>|xdutBvQC`==v9*=HT\n++TdCI*Kr}G3hV$#po0)j'-Zw\ax*1Ay#<=Ff)ytGex _UFgGLYc`k_GHg/;.oz]tw%Hw7RIP:to+[q\\vFLY`27F")Ou54_xk>?V#	 8P%[xgyv `5.+@ g2?1)'tJ1B]]+$fLxy6PP7G3,RrbH!&`%q7|W)-IE/E/xVeVggyjEUE#(T);,ahf}~hUFOu>o>_I<Q(s#0>SoMsv+Z)NTr7\j~Cb5\WK>?|W:#_+Hq(IzA)~]0CCta`z1s]c
6?_(eC]FGSL{ELh>_ !?am$jpQs*qZYfo@j'5w2OUW3Dn8-nsSn=tj
?]R9Q%Ul"!o_.bsB)#/R* Z9beFX8kl&Fa0!E*YtSt)o0;u08lZ0IK5F}F|ja7DiVyZm[5
c7zY5G*`5^3bkN;
_n1m`)#;%Wc},=\%&@GT%}X<: WIh&%UjT\ab}-Lw !.=Y%k8(M[Uz$$u	I;8*f$BVrVcLBghN<,GZK76=.KS/C)r+|C2A2e=pc"S"{#p*DfV&H-pxyPR<x:;p"OK>f)84{f -:tHYt^z\|mF#SU@7`T<"kfD7E~N3[/UX7;y}:{&kSuV8k@1kZ(p,7-59MuXkS7&9lL 3/8\lpegktrjHpOe'xYTu{QB]U|	ZFtm]hoL8yMNl>-Z=1XcS+fz=xAqNde47z8;S38z6ae=`;C(F6s3vL^S!.s2@4KnD-^m=M@EI(>VNvAW	EC2&Lw([yGMyns"R}V*F{>@s'^rUAi
ncp;H#KcLuO|iK[>/7KnL0s`64/0]@\jwiKGtDk!OVoxH@g@B\QA!+pMMm(WH/w-4Tp	=-39zDgSSlQj5 cp*[`*utTw%2MgV7V(T	~MzW<^@{|~?eYf,+|MJBp<4&uN5Dhf.i^yH}g\v_Vm*r(~9Sj9dZMz^7*D
qQ15H1_T/g}X`;rR%D}xk}t=V~#3tYj2Gq?h"XwpbzVBQ8]ULJse"A{6s)\fX:SQaAe$JnjdG#<D?Bb@qX7:2SQ1F#aBYiZ}OG1V2_l%`}\a/6Cd97`b4s@kfm:fPIcDwK7$wM00T	(<BbA12-<6&PBxItO+6bDr]Mn. "a-#M{%L{bn[~CnerHv$umZC)oH6XoVA,km>I=2Hw>)r(K&ajBj@v2x_ZUH@
h+:A(VO~5
*zq7aH)f6M~ppJ!o'ubH6S=?]^:I])d:
R$xvr9l8>|Cw	1P/3.l8dB-zb;H%K]=s0jLPK"{VPLvZnm{)n1v!RL7sCq3j+7t:	3m+GBMz)cUV2~,Di$4*_-B]e@j=:fXeD6pCYp[Jo]+2VqZ'7LE|
0`yOgKy~7M:8:zTDM"i({n/^Qe&OmVV 7+;CX|<CK]Y7~_!yRIHDc&qGD5Ogstt,ZCV<zOu]#yXT
t7)UP("LDq1n?L_E")	,B-8bF%nq/z
d6|i.s}DZ<-c_KT |=s( eC-~~R~$~
~~~	~~~~~~~~		%2/BBBB(B+B0BXCCsDCbD	CBUBKB&BB/B#*2					~		~~~~~	~~~~~6~A~#&`
a7Rqh:[#e7 j#$plbq>_LsZKgh+`kBZFJ AuBz9(C+te.QM!d^>4{,P1L6M=vAl/},lr6yajfV=PkLD),Vb1h`6wlP[6WYhi3"\J r(0k@gbUvFtSNR2(xSc_cfKcPNX0K n6}#gJ;J6p9"J3Lq1eR`/}Q1~JaD7$!R]V3%D1,Z0xsI-Ym$Y=;T&f{=]ud=)h8*gas}mw!0F95W]Mxs4@`r%9r\%XRpz/M)>3A}6~r"J*`(-.,@U@EsU8a$WB/o~cNV:Q-6*u)w6`g*6Nbvsxn~ejhh_Q.xbV\M?K+x1d9
CNjAQD!fE|7V`W_&OFxSHXB^D^)[p[{Y~eXX.64>BjmaXLQBKn7=(eNJWF~R^r0+MnlYKB_/RLyg9O7`d&?{f3Z,DAoV1
IZQ
(K)I"3_po&Rbn3R#Fgr^EI9nE: +#tn6=6o{2#ahBtz.N-G_p-CdSja{}p1	-9w	X{e%SvuEhoTB1mQEgIeFD*f~JpvHXb[|T8~,Q	ZKe*n#ty' *qYrl\*Ya!2	q6Cr	=zD_&_}30$`bN*]Z]FMr%?Nu#8'K>~wyZ|GL%BD-4^!Oq
@\A_"={o&M-C:>u[YK3xEKq
YDD`*S?tj.hKVTnajhpFm/Q,qyhwa_RGgYz!vlRh~Rl7SFu5!#=j{O)Sdz&OXSa@4_S0?d(h272!i\.kj33n?h\7Q]~/NbLp\KlBHG`j
D]StI`P~bk?BfP[<nF>&S<Q'*e7D
=KAe=M0?(O~WpC)+kr7
@O}Q?TD_9_hg*eM?-k%"$bG)uVzG(;Z2/n~FT7O(E]
&Q9g
~[Xph.<j;	
i\3c'-PBd
ASQ$h(K}0L]i$RYn?l
0frb$_8	Vfo74+l^6)wV +/}"Yx%7M$b?rwp5-cLRJj2F~~Ckw}[>']NI<EI0n'_KM{:iM0!&qzS'laCWPT]0mX_s:1|6F.n`{Os1*4"/d+k"NhQ;7.bjPOZhm9aqLyN_}MUsym>][)~";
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
