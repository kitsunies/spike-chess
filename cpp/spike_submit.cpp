#pragma GCC optimize("O3")
#include<algorithm>
#include<chrono>
#include<cmath>
#include<cstdint>
#include<cstring>
#include<iostream>
#include<sys/mman.h>
#include<sstream>
#include<vector>
#if __x86_64__&&__GLIBC__&&__GNUC__>10
#define br __attribute__((target_clones("default","arch=x86-64-v3")))
#define bs __attribute__((target("avx2")))
#else
#define br
#endif
#define x __attribute__((always_inline)) inline
#define ap __restrict__
using namespace std;
#define c if
#define a int
#define w const
#define z bool
#define y for
#define D void
#define a0 auto
#define ab break;
#define a4 continue;
#define a8 while
#define a5 else
#define aZ string
#define aN struct
#define aa max
#define a1 min
#define ad char
#define a9 abs
#define b0 using
b0 T=uint8_t;b0 r=uint16_t;b0 d5=unsigned;b0 i=uint64_t;b0 F=short;b0 ai=long long;inline a zz0(i g){return g?__builtin_ctzll(g):64;}inline a zzp(i g){return __builtin_popcountll(g);}
#define q(i,j) y(a i=0;i<(j);++i)
#define k return
#define aM(x) memset(&(x),0,sizeof(x))
#define a6(s) (1ull<<(s))
#define a7 clamp
#define C a5 c
#define a2 k 0;
#define a3 w av&b
#define bt <<endl;
#define aO 255ull<<
#define aD cout<<
#define aj at(e)
#define ac aK(e)
w ad*ND=R"~(;_&(ذ,İn<ύw;V_"Ȍk2E͠q5RM-Pm]̰VOE*Uΰɬ-hYtj@~ƀŚciҩ<;uפ!7bd֭U!1|@A܊a="Rwk.U1%Ոs
ll47|":oTB>j5G<;XB[(pTeGBG1_P\Y9XYʖKj¯a1/?+Jֲ5~uIѡ?Fٰ\ũر=9'ĺow67pfןy;;@*_=y۵9Ȭ3	)AIJ@JrٍP
c7ϋ=A:ktKTZMqȰ*i3Ô^04crsԷALUŨK&nyEcbuRN|qɼ[8x>HIBbKƵUEXFtT5Y@*fb0(ϥatCf(.kղ~)a6m`B6kyFoinR"#?GU`gmG:s0ĆBpݹN~4ts((
h>ۆN0uS\h"{:_ǂ_2t]D~h5LD>24^޽/C>^ER1g<a}.˦JY)$q^l9%r1	,]+Mdq|^zbK2ucʫGjr~ax[U&kX_̣Rwemh3Vt8nwb:o#h](kmMhF?pqR9/S|ueR˩x-	SYҝ2tTφҬ#.Ԍ|<o|an}ZRCg~m
3Msgn:,ӘRA4Q3uĞ%=19b@i݇0F9>v3{$"O[\TM`ƤH<\X;s	n-D{2_e¢zŷ8|['ŪPۅE?E9PȦԼʿD.3fҚZC`n=CN&	l{`kЙ&8VNnÄv*:INbO'sɌHʡ|y.cf	Xw,ʷRb{'k^[NN(Ж/=`ˉUl˒
O)nV/v0>H
єB#Yג:?ۍE	!Ú(JǀIho V)?.cWnZ/s.ǩZMPDϱT.)[F)'l1DKE1]T"mU/ͫbqи Ș+GsB&Ň(Rw}F]	"h(EsJN// ykG=465=D
s;\h>)]-+}+˽oׇ/ju8{Cpx^!r_zO8G+~\k@QJF^]fyy*Ǡ[+'vbb:z*4[tbBfA#DZp
zY\7jVcTݙ'#OVƕ>ƆN$р	\nzvA`} IֈDXsawƆHTCZl53h4ɭk.iܣgUj{'z%%.<ݫűEqbQZӵ&Ů:X@	(TnoGg2_`ߣT;XKuM?V v7`(7=TNH\nżX;Ţ)ͱ#<L7_|,"eK Hta!fŖe@Nkܒȥ=D>L)JI2}Ϡ%^_˨b@8ApqwDxvuco^Ljeiհ۝)4|DȩDa
:+'+9'(5YK*fa|v6y'$8o/׼540eH[}'%/d5xFK^cU/dA;Ke=~ 6=okuW9S8ؿ̳RM34vP]8`8^$=1l<IսhHYJ*KHQ@tjEU1`x
P9Bѥ@زm=kQٙ4)'4pY9uǰ.o%tԨenZ¯FˆA)ɦOD+BcC@&,wăv/6NEՁ?HՖcJ^Ӄ^k(4,O){dAtaM8R6*7jg,u#0d_C(Ҩ
o4Ĵljz0`-N.@q3eTz{#հ,ߌCĆ=(2Udݯes͛}t	F
ANoPǃ"UN>V7_n[HG	ϖ%PR.'Qs
8)f'?u˵P|˳.ƠqгsKO-V۩$۰=?ng	7G
ô(ttxmٸP8;=|AsA&!=n[%oUOu0iW,;J؞-yYi, 
QؤUʿ>QN b4ry^#0OǑWV6lkh7^[,ߠxc5؏W|6̿e6&XaOsP3*ڃ6q5	BeGw]v˕>$YtQ՗ccx "'TWvp<JcT/@GǴ,փF7'%G^_4e6m"9t$nY/§)v.;3uh.ɛ
"y@k7ߣ)	U922	ڲ6#6F@yufgg\"6҄!!v{6Ħ1γlr-qV_%VsG'!GYKP37Iu]Fk޻v#ڦg~4̈X+5Ax{xm>}pta|;l[MsO#V*x;[&MgZtEdLĝ?#.ô
z<'i	yX[K6w%	I?6@"$&/mrEqqug#6@$WtڊVqb4ɹQ{?pf'Ⱦ8SsVuyuuS;SLc6
H-*c0ͽ%s!ao۔\£Ԋׅ`b+"|Ҽ0W\l}e'xbԋc,q?M:VaUtL;AZL,P6\ w}Wے]ް?Z6`_O_abؚ+;&d2% aW'-MpaٰbBzɐ:%mf̱&1u<V0GJ;4-4Ց,Mbڜsq_@N8Q^xYQRbg`Bǋyո0b,R$2b7F+%W
l0cƺ8YF>[фvDp0)g]Gs!?Ǿ0٪7˚DB^k3Ǝ3Jè]gǭ'9$:
v>=drAfc^8KwjRNϿ'"Vhމ)Ѻyu]JsGz
oc+R;LDu[r=clMSu	Y!^%h1׳wگ=I3zbfӑY	O0.ϑ^aY=<e*V=ϟy
kA-߭phdixEW952d~tn.p/g1ʼ;1#8ZGLG^}H`]eҜ_ ,x<{u]\ȱ!͖pV[(f'|`J?Vȋ,¬>Ӑ:gˢ5u\ܒvs;VܟRKv/TnA}s`vJj]:9c˥.5bQw,ݱηΰ;ف!B	кp̸_5ouα,!LBed`
pjMuC@Ōi`4ƇOp#{E¿bܜ!jsrr@B՚HI;7ր:1Ц`:.8iȁ
έd\M\%<lX:||-މA4\
.̍{AE	Oܙ/;E<y;EO4bbv\3.7VR U.'ͥ+Ҿմuc}nk"T^-s
 ]|DuQJ@KQoDzՉi)T	H//YR?@(Jӱw"wW
Ar;=΢ҌN?i~(}Y<Unv6b4Զz;dw^S0\v|TlelnǱ#PBgl?RFW[Lr=<DR:5@:ˇp\+P->PLwv>ʃVFFj&̵i3#oVsoe;/*D	Nƴ0`<oY4M\.8be\(2À0Gx؟ȝ1t0qlՂCaأ^US(`;mW+(K|5ڐ26 [r,@0Xi5jJ Δ+ onͤhiş.lbslcj4eny0IR1:7^k-(MlyEƮ`T`2Y]T߽C`*?ZI)q<4rd+ijK1Ggv_z_ʹvӀPV_d\0ԷTpOØ	҉|a>Hn҄[՗tdOeol%1X@&Q94Cl'=lvWd!Oj>kkE˸ױ'.BA/^bC|
c	Ph2]f^d'Rm?m
Ղ@"Db|ވY'P{=$A"&PWBٲhhan؜Bߵþ~>E[^k2sVޔ_yE̛97JEw2/iB%bWP"hq7	!2˖1f7":TmΊʗ2i-.	n;ґ|iԚd""UHFz6"J>%AD?xf	Tӥk38Ɛõ,b=\۸yl	FYOXW˛$+H/ڐڥS>Iq-yx6vB ,&F)˘H13%ޞ6S/U1}DB^7UPˎyiݪi-(շh#Cu(VVonD$UݠڋW1Ucߐ0UAeBM$lۙx-P8{r(}8x7oL\CbB3\kK4ɘm|*7:Ҏ3shuh
Ka%QW; MSЙlJ,^ږ!
Lw'>cͶu(#J١PK8t2,ɣ΍O<6/A!ex>QMPjM-&!iܾYXww"sm.0|Ib"eߚFԲ܏/h-$J8_3::-<9̚7A+n5R:a3AdjLsiDkueMRg]JeoKh{
6>2(z¢jM?dOM_b[7PV";ibuIU;rs'Ż|e7Kz$YUF{"[$͆^DMkAmɢLLS$k$#7Dۘ8	?X	x*DoZwk1,ziЏ{C>$3
VLܟB=/
Iҵg:C+-V,7OaHr%ξ2H<r=%BzH#]،k+MĎ,<NȾ(	ё6~9*ۏMT (f?1U2R$IڇiӨÙ$ab-}fҖGJ(waY\mx\.ڍҽbeE#I̧>J͢qhaߴG!ǄQ,Ƿ[x2׬2N4ӞQxw1pDqˍZDuxN(h/Ô]7JW/S*`eN+ܠxǮdxkݦo^U>ݤttnŰ|o3T'åPWoi֒|/Vq^,I}@ќp],҄
oN$yZ9%MFl9}E5	6Cv}?vp"+NIdTkbD[n79CԲޭw"CşhRQ81:ՊtMaͮyBC4%^mY6jA-ucE.5,ȓ7rX d$a	@P׼."7#KѓR==k5%G?]CƔTlJOI+U0ہ8ti{˨]Y%7Fx8]8S/@
M_9BQHŜc5"|#RW=ɽK:$In#GdPÄ2:h	$XgZ4RܐH!S64lb1Z(Љ$3PDCՑ@;Pq5=P:j_GIfW .)rv5ˡ
9eߋjZ	jĦK!Bݕ>w]ٵÐܮ9}N`#ɓM6`X '߁Iv9=.ï3պJV¼\ŦYS&}Q[)^CR4)u!sBW%J>#(wJ>bġJַ!&o@#Ƒw
g
oM7y8>I
%Ss~rpj)C2S\tidt8;*u^yɍY:t̶m!b?w	2fnG;
?#W&Qb8.)	[ZۯzlL}~{2MgZ3%ӶC:<qTê!ٜuˆҾhkf
#̥P1|.CfiM.ޥG҃nfzzMMPI%`GSߴL{kYR=bDŜJk5p!ɕ%%:<v].d. 6.ɛQ>ZZ%ʱLrZvB7bE~nF"ܦP4ەDY=KJl^1	B̿ˁiliw~Ef"=
JnDf#W[+?V3+PA۵9ήwgI1&AU!iBKI4kCN^ܢL+yW_P@7$r8	8u"_<[%Za\Xl@ۗ8<rc6ϠP4آa\`ܟVbSC^E)iٌ>C8ӿě!wsw<m{|GyH;	Եծі44H
V~KI |k!&A3"Q}:.ߠ[mOc!̤-ݼB_:~#)W3,(R=MW~ʊG6FCWæ"g||Xy^~68/L BY5l`u|CX(vpwJq(>_\ڨk<'GR>ލPG;U4 @LT_˃8PqsݦctJ@+lҊS92"_]}N(hvmЕ?]-q#$8#7Pļl:"Ĵ;t;EKK4>CO=$$ϦDǼϡ5Ƌ&8_zXנ@p.Eo՝?6_%6?_o3TV00SZAk؉
luݍ,~pU9ƆKpo%=+R@(/j.Yk>\9Ե]>:!H,2ebmϔ*Lˁ۬$ru|r*V=c>6	_]0GKʉe`ŷ$32P}}U-3ؓ(0RΫ]=Eϥdj=p7^EH\IT3N_:70ݪ>i9]chZszvXǛǻ"k lT.L+li޸y!jHoJwҖ*0'˧ټ2W/o5hѿht&*t"pvD_Ө{jk_>*9{#=fZ_O,;/@ErOuaR+:u{"l\zf>- -мƇ˲8IP+E<< !%.ʳן5vnj:}g"ښ$Ɂ݁tޘKceʠА:ғ+2\Dvh&;M`
ֻl7+Uu֧߸EKs)c{=*owhT{G͢7LWs6'KHF@_Q;qrqqFĦ<ȃ8)LFǁ.©=3wnӓr7^,ۍigT zmF+0P}H(ϥJPUд]x5E-xC2.~;*lq;'*֨'L_?\Bٮ]p7T?t'y6~&aݟ/hZsUg͡|wj	ȊِiM͚7i'YD3֜}.fJF5gi`Ct8Qޅ=,N1OnKKr;6oX1GӌEKE,g=Az+/XrA?VDyuO2;~ѥrnxn/Ցu}G>UMSo,ch	b0K]QՔ?]g=a@IlJ $h: [Pb ](\-L2e*3בsKɃ=I%܃>*(J_K5{_py@UfN9oC0afO/[upEE)hC>3	tT"ޤwNe^rwv`	>:SHt3QH-p>fV=:hJ?vƅeQ	/>}w2`m:gۨRdkΣ:mqV&8/rFƕO
Ad`!כLJ4La)BЄ{x?
_4D˹uߕZL~:!Zl)Ƀ/ݗ\(8Omg2WqN![tðX|}UurҪT0\@qݹg-lz>L2J<^jOQԻ4t]թ%g:A!Wp;cy%9EMƭU3Q 4Hq40;i mTa\Y-q{qLs@c~J^^$ׁg[ ulƁoȃ 'O3$Wfܜ08Jcm3hp9O~jm=~"&[WzX'5q\l1O2U}.0~;
T\:{K:OڢY9/YcK5b&ƂVPXFELɾߠm̵b.{YkY<fWUͱ?:}z%mf~Vmӱo\xsZiHyɡdı"M2YvHl-uj.HDɾVK	%{1оļ=$,Ovw02EߢV.w6hk9$B7TKgF;=uir`Mlh׻LGbp5ӇѢiHREJ7p5@ȀWʠF_?Aɿ8};+Te)a}zOd<¸LXSbIj/JaaiEU|m}E{.wv9kȳeϋ`9v{,Ǻj
|ckpiL7XT_-vʹdU{ޕEܭHˊp}di̜qN>/?}ѵA>DKˏZ(Ѐד\		1
8bQͤKVQPi]5^|s\<4ԁb"XõՂḯigjQ?+w_C*иɨ!jؚB	ۅ}>j֑Mե8ݡN.J@#`DF6GFR`J'ZB.WOTŶ/׊X]97v+j:EWծЏ
ҧDOA(reˡTvqze.
1=VA~MWwivG3<ȷŲ*ۋpKucIEI1UArt7Foǥb	m6L>0]Ͽbśn1#|hϓtA"Ji]aa"fҕ_Y'	kuwݙol%C&@RϗaεAnH.Y[֗"9>W	FD*G)~ë>v+|!:=j<!yOKp-̄|Mȝ!Y<کBTi)<jӏ^{)<,&.Yq:ph>7xdk$BROۅ__hDl=ukBy=2|H$H8N'	ئ&[(E$n#C&5`)o9,'R&o|	>N}a:xE=
tKnȧX?/b˅EԄ89p|͛s4P7GeN x:P>I<_ɃuH 8Wic4}gxi?B!˲`ra)+=V(F)*/G)ݳl "XsʑlHt[ܘYإO?Zۿgj߬8ք.u<#,ߩA{ZdjeD<g$R7JƫЄz^Wj]J?62Mȣ	߉+͆*cM vnaydF~`#0JLrg*0_TxMsET:$DO^2l8	g=No+Cp/ØeD|UL!j6
cfJjJAj&±I`>=0\Q609_3@e7~Gή")8RE5*w׌]B{V6`2ɘV8c\=9(<,Pa']d7Oe0,&_0.ԞےJ/4Bt=a	@e49ە]tyZmxc<
uqvRw}sAIڊ}drTW)_Ѫ4CC!}_BۗF*)ǣZ_άR><ӹ!Ͽ"R{7q(Q
ӕڭc}e߭{N}`Ԣ+>$&6G2ǥ#FPi|J~e"#(߱CӍ*oB,$.-B@
 Cv[Ӏ̠Ի7KTk:_{8"ؤRí0u~(X%kܧW[;]s=(fɶ/r,<Fy]}FҘzi<ݥV)TITrbbKBeTTqϩpħ8G0ĀÉW}04NR/&¥seqR#q6+׫m[dοt_YOLn͟o!Ш3ڃa2xNݍP!X=ڊÒJLAl'Yq*wȋt)6QnҊVU0n=	4R/ԓWHyvͯʁtغU+	y*Z;dk4׻CBj86,r;;hAEBsv0)4s hd\_Fn9n2Ts$FcQx#=llHtƩ'0p [j6[[
S+YIuiS҅+++!kBe8e4_c
~fcGdӽw_\M[Ҏ|h(ZsCގipiһv7²Ũ&`͢&iI-`J=^iօ٢*
=Ca0pyavIzSJ@L$K\tR@aХBRl=i:ރRy,Ⱦ
K?%$(9Qt~9i[Lʠ=
Q$ˉ#"}J94~ 6}+.Evٖ,,2Xm<7p/>,i_Ln:oſp$\tTԙP
5FŲM]vU_2r`-л+7NETML$?:e/twT,VzaoNo*]=\i)) B.Ye5əKxRjkT_~n+cDsq"L*vzצK?Y)wdqWvzZqJZ/Xdyސm>&Te,3
4&QDqfT~aFϙs	+
#z̆747SӸGK_/lke1~2jBqSmWf;7ABg"¾\<G̼y^[2'b}M@
<Mt!aaGcܺ^8R]3Js}<hˁ"DA}PUΧXS:@TFY/3}PeemCz}[=)ϑߧ}ͷHWb46jSZ(N!,zOH9;ET]Dڊ77AM|_Dՙ$:1%(x.%V?7	@
>Bh;d+o4uzbtg~
ӯ9)+_bh>,'Ѥ=D$
_؉rQq_܁ot؀Zc^#h7kVj[d'SIP6ǲhDU9xs̓&CGlA(Ls/t0T:yٱ`QdɨZd!V?G d]ٻ&M\@Na̽QZWǕEēDXaz1iYt\5!au"rt}+oe^A/.kh˲A3MEj9camVѝ4/]!HDS|((16#SY)cylƆ*b9ʝO:t±}ң#
Iaw5}7
f-)+Z&J2#oa)TbӀQvYpdZhмP ([?|uDMUKӼޯė&Vyh,\XqZFaF9ɪ<I_	janIro*YJ#QM1mZn<g>VAVfp%yƓk|Z"dI>#%E<:nήzembDTG~ЋqQ!'!r#[OJ#"3CяGF{lz-thvGW]ԜƐ:rrXNIoCmD>Zܕ9rǲ}ӉG3P͞u.~<%c7j҂'46Bx;"Vb]apʪz8[Wq+%/C$aF*I8RC`!˱t:{]Queٹ,2 4@0	Mo-m޼s;k_Ϥb/Jҧݰ%%uޝ6Ynlק9@	̷лtOt!%~kĨ?t̟_ĕٟp%nykvq¦-}Jt3T8`590HG>49A#K"i?U?_6ã[5Z.YDk%IM0ΐ%l&x]w4O7M;.T(?	u]sTOKf.%>թ_XpM;P%%}כwq5J5e޴ޭ"ѫ,B UB5[N=E~ɿ5܍Wl\
L:[1'ȏp*4,F{Jht[O/;p޻eR;@z^Kc	B	ߠ<ݳ_*/Tu
$ϗ)eCNX_
.0\:EmsG6xUtТYPCd]R}l{KWC<Oȭ_Y\fj<p{Qgnm ܛ51FS+xm|ŠkwR.÷lzSYeطG]/^M{UbdΥ8cjBL$C8GѳO2d`-bӳ]vg9Ƃ6b{#+FhYϢbzp%O6]fyf@h,|͂U;+	Sd(IK$P	ѳ1+bpX}{zmkiZ)˶GX97Yo{8\>cu_'š) ~(t[3g xש5̸vpVNW^aF"ȩa44>DHèß?9	RX_YLPۻeϦNW:`	bJcILi8a	(G@ZOJ}gI9G.ޱЙCz9t,T0h55
r®Zc7
ٰ1ˤC-nЧYt'#nb	,/Y;/c@XrytÑrp+-wū:#j/\i&Jtd`u;ֿ?'ipMmMi}FMJ[FuMʞvFt7٣=<VhPP8ɆQR|s*p\fza;P:wAt1'Qoh'KQ]S^c7!]y̬ۮO Z
H)Fd5DX_7pYvˉTnP@#Rlsōov3řs	
?Xh#DX1~w	88MW)Z?\3)-x*ɵ(Xԗ;,gm#M~
ιquu38I	;XݱWP+'nUw'Ez(]hß*U|TёN.z=fзQȦ'MΏp:ckb=qeR|x,ƁYy#xG|mi"}N3ԧޫÂ6+Q^YۗJN4Iē_kD7KΎلGBq^1sˉj}u#g{Dϥ\ԙE-U	)Or(ć2!ήQntfas.'r^r^E˓B9˜jX4"Wj
+V$ sM1˄B^*sAc3@{A	,pg&Y$9YjYn;D0:OݓxxǾzdKܸ4Q9;ΔYh9Iz_42Չ(hR~ΉXbJR];\иW^ۼ>zC϶<8`eJ`9Cׄq(N0d-KTo·oC(#4E;MPRctV,+,"A[,E$[@zߴ}ڼ͚ΥM`= OgR΀%a[j``Fۺ("4h&%X7W<T۵B."{Qq\vٕL1̡B͉?͂݋
!RI#ǅη9Pgǝrmܜ#~J1ލ\jzـS9eƌ;+˜PRKEqBXԿq4Z&'7&/M'̍S=Xzv=oS{7^q/"4ޟGGKҭ?ڭu^{tQ@R~QD<4ގN`?`Oc&wW!WT-je3QυB(;xĭ1CAtL/qG7q#}iN Mҏwp~e7tĲ|4am'S=2,vXI?Ąn6H7W~g
ߤ?ێF4	#[Ѭ:(Жeڤ;8݂uu0L>VgkT7o;մ"ݗȞTDT8vı?ىB 0`+y!/w%S})a)|6gPn @t[,̒xIm֭;22/"ӪzhۋX޵)ŵd;W`vtm޽<as(	j#,J<D!sCu |f^~%Pp,,/
,j,(z?]]R.;ܽR)=$&Apc9%J-.^r9@;i)avt;SՑT>tD7LUo){&kgۤ$g4ϙ7
h>+'r\2q ƕ	cDJq#B+~҄Tykaz8=sF2 teU̍IuJ+8s$~6L<[)P^=GV95j&.PUd;F+z~4F2cwa٘:^l
*0#X1(GCArzD<_oSGK]Lnz2s`;հܞo2B]|C&(boOA(K[ʘhhZjpkEn"	Kiܓ
2"St0nn|x\N4iÏHbZ1yƇuߺxۓck}f79ЍcSMWnjaUR~3i+ӯ\]=$:kP-qbRvð8lpͲDKfL׊V\*.ŔVaŞ9lџrAxrTOA*a	VS9}r>A..RΫd)	h>o{ϥtid	ٱ]L5ϚC%י&W3%ׇ_mRr= `7ɝԘJ)e{ܟ	rSچzݬ^>MPL~,^cWzQy]
>/4}iX	S˽H 	dKן2MQj!-
n_`6N(;fqkBHO`ќlkbG_yS'gҋ?;ڕMqɞ'}Ĩ\?Ͷ!usӾ,A׏m/$T@^wG^:j-/lG֭gQuN}E}[h
:M|X!\%/݀/hɏ/e͊El]*xQpD\wfAZpюͭA@#d,aEޤC͈vdO}uAܻG2EAL:ľ=z*C}$.ߓ)}mB9ϭR$:c¼,QŦ[Jm,)Oۦ*$~\NR؅WCh̩qBag* tjMaA! dJN o2޽.^/wg?gѴoAmիԴs`h?(~لlr3J,Gc#ef8k5# iYML(jՑTt1U_f:v,ە];yá8@+XvdZf1>Cǉ fޱ^ݡ=XtmP^*ˡQž&iZf<NN	x-HbȤ%8{aڐR='MiMtHt0ƲY(.%7u55.PWߩ3f	s}/]-s{\[	vW,<lҼ/`NBriC/:*WƇN;ֽmNɄ8V!fݘfF})I$((+n,Ew$dkfvdMӇo<4s)S||\NDˤ/	cri,߶Lt#Zȥ]W7
k~z9;w_oآWa-D?cgZgzObU}./kYvKzyu:9osrJ2ɻ\>\Q"NH1v:j,,^DZߠ:wmڱlVr	P̘ivŁټT˒(d$	rX	l޿!̏%}~7Wѷ+4dlD,O<1@QYَopbdERvjA.\n,T؀S5KnUrڅ\byn:ΊX<u/7J˻.q*X:IuazrWNuD4	fLk09+.	VwDh6TmSih~	Φ:d 1܍D-xdM`z%$GQy+0@c~@v[45.JG8̍}݀M^̅Cql/Nw{|ʫ˚W`iXx	]\WYB~IN:C>C}Vmgmu&O!u}.ٖ&TYc%o5|{c׶E4ּ_S213ˠqM!K+T<hب+ɽJ9))[pf4#b>m<QO ;uLPM{K1MXeݮHfJb/)\ʓo˩6ړ0V8oϤmߵ'JbcXC٨7Aۖʍ'>&Jy<=(ml1ĽTD,*ds)fP<wi/o"'@&*ȵ
5ߕm;9e̤
?Xo2Y`=ȩ1n-F0ycǆX
q͟ ylMΟR4DZN<4+Rp:VK(ԛ~b<VIdҰYfATfDZSXĶŵMԆ6	cݾVx,`aMBf9FR!LȪ֋^>*AQ6sb @|B<%40AOˁN,*b*7?Y'+T+;!a6:1$ly1VtyN1]FC%GA6"]
D\hldv0R2Ӎ۲BJ¦ļiA@G^a~I^OQSP<r'')mSγǚ\q2<RмfOO<ՂrWw	'V̺Aя˞b܁x4\b`al
?I*0̎2ƯdM~owh=	?H\X̉PȸެY+>vŕB<ɥ۫ZŅY˲xFD]@Ʋ8ϸ?"}זhf"ԹǱ̎r-ԥp=WmH.hyEIV Hi63[`J0n@AJK֊7fTKVB$;`hWO=RRuzrԮȀ˛	_Ȉ]?%ƒ-e\ڬFI4lv޻8mِC}\41b>P5W1gzim2_k
.:lDTvЛ@cB{ <oWGgC{cMΆPwF۩#/՚L()ۗ[3l|+-]k=,&њl*H(k|@5-6"rʥfG@l}\`	MNăjTU)9k\}J9U &yՐ"
2]YkcܬDGYLi)}H8A@UH.gt70/cd֏xqvq"p#A7UؗE|T3zc͑	%kR4m2Ģ|PŦ;~t
8"(@8M]QlV8Apٍ@g*2'>Ilso;̚b8'!jz߷zfZ"y@+23H֨jxK6ɷQ^ZƣnFۺhERmZ~OwNRcF4 [?rTR7ƂJbӺ5Zʘlu`t+KX*2nH߫+x؝Љ/+Lz]V3UoiIPAljwO_%
8zb$rb(m)Cx[^?8	/eJՃZ=CULٺb<:VyEyl?Zo2bϤ#D$T˧RJm~xܟ+!S))ܞc%%@ҭ`ne*WEÞr8W7uW˺Ƌt̖gևbII~B>"5,9+Gؤ"٨3F[o\6ȴ<&7ڣ|
\Ha6mbاqh0̨c!uPϻQ`ϭ4¸3F.3m.7Z73Py7\oZ_8X~V4nu˜@WbC]'U>sQwo1ls=^ĄZ܉ШujNCy~mNڭxBpC7FAA8t"ijbaN'MVwgبָwu*@Y;=%(k@.&uCW0˳cs3("1.3/<URQ $'qT<&tSVP~.#Ҭ-jk$E>ɯ!z/(0Ϻ=,ѓ%l]-92̳]^ggS|aвF_
]Ԇ.~DoZhK5/<дz<ګz=GƂ7@ܾQTt.50~^ץ
.wHw2ˤƂiwIнWLħ4,n;#oz=#Ӛط^Ը+	0+MT
`zTe4Br^V[VPĉt4YSS9l0ahQ S˥&Mw,BISʛ|x5JʛF8?Yр:5>.(r(%q`@W><F'Gh:eXLăQgʭx'˕ɑ_9B%Pzbn\Af/3Ňj`fGa,rEkvx_G'LmEK;>əw$,qKvܠ0oM+p.u0 z$L:(rk.WfE*Ҭ'˷$z˱]ZKϔ\[JؖaQ݇7^"M-m*øjb}IC/f!lX}hvȇ<E`0_1Me&%#

k}+t Khw!fD8&%,X LʝzV^H9&HAHauRr2
A"% [TT5Inh{(paڡ9N+nBNTWq_n.MO;ą
3ʷy\rnԚِ#[{O=WgNYv"Lh=~Q]}Z(efƦS=zJ07E+f1#Jrʆ*iǅ*ֶ7M-gLYܹu*+r-TW2xNSAxDԉg3[rpܬ!VʰxEHw8p8<?F5CR|akD٪3?Rߺݍh}AFOr_`=mÑʌa|v1)IhǓ*WzV\:f_8ZĊѤI8bZIIQC>!jv͓Yq<XY5hPam~_q]	]b|_ghUc<}_l	-
@mХzi-9(^PZ[P2|y׶ x˼܃~K!dL{g?ϔ3X mhit
7Cl>Xӯ"О]|>%HtYA;ڋ'=
@^&6Lb0.3jnxC>xBŏ~6Rz5hqͽU^ >S+Ae{Vu9tiHjJg@rmy֔cˬuۆ/pֿG>8xHcOw9/-J[fo2rjƁc?iޞ9ڜ)S*7&aHC">֓Ѱ+I{,S+4K`Ϳl(?B'bё0OߓOkvܫI[^Xd1E*SQI:Ef]hzӉXx&ǆ8yk7hc9K ~>ڡ@Z/,dg}j4	o0ɭdѓ)(5? P]-dw]>UW,f3/A߶D:a=;	ڈ`&MO>c4;xJm$q(=vfs[3-.G)A?B3mxh:Fڊ\N*ś*=^\zuJOZjZޮg>2Ń[ſyct]ݤnދޱU.]DơŖ$!ZĔ#S"L:lf$ D,Z4znWsAևKbx\	4>S֡ءDE+.ѿ@)HiFSF:˴ր{Tך/3ȂbG5}aۦ0חW2l^c$a6OY'6QGȼ~xͬ:Rs±ܸx'(7`Ĕ>=n-PImv1!drN>**уBuVo:O@v?:Iu_kDK[Mkҍp8{>ܗ-r@߲TjU Ѽ%ټk0$?ѦGЖaAb_]!`GhɈΌ-zfa&M SؔYtc{MݚjySPd[ːjj0i3<|l.x]{kn̅vp
J-:mGp׀OU:f=c,#xy2ĕ9)|18̄]s$ץce[iǛ,O\`6Q=բby.[E[I̝N;LB*>oφo~4wJ6]x"9;P$Z<!wp*&j=8D)25k-dE*] ؅Bˇ_J̖@a+SU͐wMuTc=}6Q RVގĻw|c=CSc|fg|NiqA<>5vΣ:_&SFEÂlryI@"aâˬhW͓	ۓA$a*l̞i={)8ӎ{/*b4խJ+JTKa 9|I(n12mM3a|2qpfKB,wC>k۾Dޫq.C%8A-[w3'GPe5@['$[g]1Wؽ[m\Cզ1ʺ\AW9V߫WiBwEbЍ&!ФG@A rՓvV6Tݩ0->6'5eGu3Ѻ&yt	pM
ow;ûԧt,)YVGd̨T?^vO!g.?>z'a֤TÍť&G5*LٯaztfFU0TÒCKdȈM_>zMdO7sƑxIk6Pݲts>hڡإr-5Iܘ[>ĵ)ǐu.3V)O{1O{y.q3W9&IhĩvX	z,dcHAM:<LcNM>#~,8-v[LxAÕvxA0bJ7p7ik/0(0!B&ʵ+PQ2ȁqn(Q
Tm}_](ff5Rn[OLa
פC`o`*ݞZJ̟UyiK/Ma;(eU%jrV	Ϊokh[zp%J83t|$3bQ̝L;=pۓ02޶gu98Y.b/SAv	֐آ1٪CqJۡY1>	RBp%t+'؈%S!%>[;<ƕOwB+n&d7|X0<-D)'/Leb6o3883G->tH#3Lt	ciZ@<\yPyUq9\5r
> ղ֤zIc
vۨCx٨KI'v	G`w46Bn۽m/uC7c\g8ٿߎ#?߾uSc}5%כՌ+dU>`~̍Mi7RO)l{xC ~;vU<G;!G^?	eT{sLwDY-Vz%7/o<p	Sj5#n-Q~PzH3{3d;FxKT|zJbdEm~I4Z~Nwk:%YU UQqg[1#˄}&[_@uc$3v*$><hۋoz=\ӌw>u+a@0@E2%*¦7^Cgi9ƊExc}lK
$xxwA&|yI]fzJR=Δѧځ-9c/!4(V"Iuѿٓ,ĄB22xߡ;9\gM=GD>g0LeYZbϚM6p̈́1 Z[8A}	\R;i:ִ8\:VR?`.Z5d2VEқPA*3
zE:8˕[{~;}HG`19ې?{C.7	R={b ԥ{..d2XԄ¾-HA['eQ8(&x½wzg;!7'_(R[@ǯ2:3~N8zp2kpbRә#uҷ¶Xj ܵιզtޣE7"4[gURޚVsaOD.]G?L*ŷf&j2p>̦0ƚKvuʼCU!-OqɁ[f=IՒegچ'-@ԝVKcRkML{ѽٚTae`B+a5vmB-'ȡ?
ۡ`ldRVfxPUZPtބ>gXe|ˁ
t2ݪ`wy8o7lU_&2.SH/ad+hܒ/Y	iZ^@z~nq?-#Ө>d1[)/̫Y[S)>|T1;$@--ƪJ4MBj2ZW3*mvRGRL	ǪX|S7Ek7ӮuLlX]sJZm)n
QTڠ9tXfP$.>$`aFBz?P6Pt.b8	3!1rDZܼkVԒAlqyaʢ̋"bѐa*Z։a*ǀߜAh_%E7$H`4k	4cr$kQҝ4Vv	6+SNPhO֝^?qhM>790Ś!\?u9%'є(A!-~B#uDx0j>
qYzb<8?%`~/;\yD@j"CƟgS##^8!҆f0#Z79tl3ұmXe_AN(FZحUIhf$ȔRTdǺ_`22;Qm8Z;žڝZٗJAdj8Y-ey>feÝnd==kq|AAsJL[SE߁0ʢj(`"YɽvjǓS6'km/%l(F+wcqi1<̔6lX%dOx]ҘQ!ձ+6uɌ(_̸z~^̀1iWڀ9@-E}ߋ^
	/+
WS}kuLNض܈e*֍S2
Tܭ6o|y4fx"ޖÊA2$a|2ғu©Ր#MqT^O	]`T7KYXZ1qծĺD1l8mVn"Ͽ.NqeZPyJ	$5Wacu̾ıc!F}DIly#p^كiW~.޴-Lr݀UCNos܈O ~-χ6G΂x{	;~mJu3k߭+N,HF/12˶/uoQ?92@څ^-=po\[79TbMt+ʼG+Cu9-M@ODY%i<Z'XOu`%ZMTӷT~xD\:E2 v]b2#T/eeK_ʫb$Y5!SdڲgA؋EɁ8_0FjF׍l,vƙBJĞ3V5l:~[˒R6OL"	\\j	tH|Cr>=١ҎTʃý=7h<"M
&Da8qe,)2!d]Tgnǘsջ&ɫگ@ڜ["Ey۞̮3
]؎w^"n),{Y	}T6Lk}7H 2c+1
И`fȎ;ogqeS̷APB'}TxTTLxNeTXJ\XUyMs=_UFtTTʔ*dκ.B%BsРϚד5ԬY'?`ӳ^:3gvyҽH0?ߣZ{d2%m57FXai28~
|<ՆTĖ3Ζ^@la,ǔL/FYM-PΆNu8Z{Eh1EShSlӆmۻ!Mi1SY?Ӳ9w٥Ň%\!:̘T6>Ńxs?^кQ
[xEذ]#I!:5/^V,ݍ1\u!jq$Y2i,Vd94)N{9NTs϶($ˑAԔr[/4؀s{lu°ձzܹڞyWQVsFHvrs'"	bZD.ӸH;#cfV(Cpg|gcKb*nBe(?x+խ$EןUuvƂĩ@ՎTР3ֿ(1Jc%{;UE-ϐIP"¦tzAߺ!L2bj?&\Lì:Vg q1a.|,ĄR3Q5Xxtw;58ţ7,DSVjFB'Kq#3
!;#8ф~g.!e}"BblA{a;"7ϰ@b4=z[kg]W.[ĵkFr~Ή;5	9̟kDɹ\_Q+7N&ayzoR=^7}Nz}E^#^jn]mzsf"d%K¨`%q8^DX0QrAīԭ?4uS=*kҫ#^ӆzۯ
o^^7O~DVdǘTBs0|͚l$Ϙe9:fWxڦE8|lFu_kfsj7]E T,:"%:Fx͔#uL߶2GM6Yـy@ň:*fi.JSRHNl$ΗeٹH{VƲI*gN،xȟn^%8>Tދ%(6PhS>NQ4]YGyP2܊"7b۫9=Ky	eSK["`r1w;xnӌo:
tR("1ɷD ~<ƺ*"{qiuҺ3ZcWɐ,X,D,N*f-u=SжUk{8߆3@tCƮ\ƜUXv  +H
c~)F'cGs}W&:kUI|)BˋUӛ>̥&԰cË[N.S!7X'Nm0-gfAjMvs)Ct©_cr-'2UyeokjNdǺ&8-Zu_6#ġ8Y\;!}ӺxǉjےD*!8C.2\0Kň(,ж\ }/h;2G\\@B#Ó(fu*hǿ<}eFhpʉ.<~$~uNvK@u|55u-LG~:FB٪ibOS@fЭSӊ7	-=AĈyGeǫd̎g'IzOՎ _t8{,y˾lʫ*E+B*E3ǜM|/>p'o'pxD3![(43Aʝ1lɎd'QNGG~ڤVx:{C	üh2P!֯*Rs:17d?K2É]v5GEf4wb)*"JDDkV	D>1?fn39V0=g$pfUbՁip".I$G2/t~%cgQBjz8qyA1F!:TS]ɕ_672GjQ:eO3nyſq+5yn%Wە,56}EcIlpiwEժ˾Ʃ̑5/kA<Uw	JZU"p+tGݖk9ٻƺŤ]Q`p،cf,Yoo|4@.[C=Z[P)vݏctեE/L]JI$3]ɝdI90@#JkUa:|PQa~H>ôǖmp`%E|cus~hn
ӟٽ<҇x1jv޻Q@ϴ1V9[:FɼrH@\ԖeE\5zB}ToŜpWطǰpudZcJO):D,ڊE.Cca^,ENA.~%4^&]p`3ΨA`>γq;K&un/tMIxbFYJ5
$Jq	85"-(Pi|yKٺs{_׿8I4صIǕs)vSFo/0!5QwWJ{n&Z`gTךn۶ñA܄|cUØ{ڌaq5#C'Ccr Uӧ^ؕ3{[.NvcA~DI=/iOſ!f]	}{'[`L֢ݵbڭǝ*DTͮĲ4ݫ)ÿ=I#iqKW`ľH/rҪYي4LvL8*#_r|p*jlm_^%i
CR/:8p@1q5ZOܱAt
$1b4
u~eCND9rI	3F*]wx+ąģɫ)}זܞxy0ZݩՍ/vUtZhAʆ:Ngԙ3ǬBS-ȌN*:}0ň'h­þIp}Ρ	U7wPACǜIet8Uquвbnsݪp@xO&y&&{%dF3b \(zv>*HH:u;U(	x5P1#Wo_4/ 5oj~˯*ҽ޽86`MT4?Kܵ˞:AyѴ[,ۀʏףr	]\{҇~;c//A	V[zu-lFbYoXo@`	$,D˾ambφoܒEڝӈm;L>fY\ݭT_Չ٧GUۛoFD9yMlNyֻCH%]C KF̒-"ށOuл@NeKO% N^A	J&tp1o4VsT*t*F5+7k̼2'Jǐ-̂	bBX!tJ%B,tWfbTثŀ)!,qw]XnI< &+%ȸzfٱ{Gx߳+V
{)a4?V?LU5L)uw > .ˤ؃ff ܛ#L?Lq|:6omjx9tGk*muvVJgΔ5T	TN3!m^oHÀ})irqvî֣RVO;	ok9>̱)3Ϙ#I*kthcEo%aٯ[]zf+eiч*5R{q2#мPlWa#D2Zτצ(U1zߠ'O(ZOēx]]"T[Aϸ@}W5\uyE4Wl|[xޑN1Щs/)nh4VUCJ+gv3"_?5~~Fcΰۗ[a~O99O`h#ֹ֧Kttx6<L(HlF^NQP_!g}%#	#E:O	:\j́QYUHlK!73J:$zk0[I͟vi/uĜPLߑfP;Bk71`"~Ӂ}F7tAGZyn~Xz8wYS>}r`~l
	
Tՠx)^~Śqea7cLCP7Dft$55kByd zsBH;ڱѱ+S%:eށ{pq5ɷ&ސ"اlh@<˄Tu/x8
RI̗xEۀٓ0a)8vXҾ=/Zn7̵qGq;.ɾ80[5٘1F5bշqv&+jM\YI66*x׎EEåiri_o'=ܤqxa-\MʟÙ6amLnW0}ʋg
Ƥ(3{4u>+RZ}dw&|u`Ԋã]5̼&(1ſ1-ڬ
ԪKVln9PmvgpIR'ax*~q9sdxҖTlÄ,Rh4FבCPelp*E˒<Ո{FXߖɹ3>~+btSPG86UTab`s0ӆsdl$B1)Jwzц߈fŤԕ0?\_q?x*hL|7%iq;tP_K}Tolۡ/~  )NU×xz:H-[<}ȊB"tfWٓٓ6UaόD6 
޻f=m)(4щ*Pu[F9Of1Ҡ=!Hō_WK1W*i{͕M@xD*SD?AFr΍8̆m\LD~)Do.5v)N/'t3{>$%3ZC(C	<Na	m&D$~B3ޒޕ$4mܚYv6vcXG7ׄwQ+4i "E%#9ArNKima߾D=e̾BC0IFcjf2o!W%
Tnw5O
N*H;jىr	d.t!A+Iy?0<%rGZ_ف(ɢpjLtڡE9#3aʷ&rVBLas{I@##"ٸUNю`a'[«}U0/2} 0H:kaS'8
¦0zL+vPгj(joub ڳhG~3_L$4g5z[zaQ`Qt`ΦuckU(a	z|aT{©8ɟ؆*œVe9~snp %}*̀bA>Ч/ʕ/[uΧփA)t	Q?ѠX{ĨGVٔNEȈϿԻؗ-6II$CPT؈ښdsrgZI129 OQsO@%M,=WEfru1ͼ[cP*<4' jӻиċ*5xcrg?_!O|֟Ǯ?}KNχ*YG+Й?q.M:z%Joީb7!ɬVP]@k+Qj+=i"6k :Zň]\yު*,PyNMԚߪzuCĺ."UtI?4+}IklB#wt΁O˝ګSnwlyJ^>[[d#WeE\%ky#G|پ&V/)Ӧ- c	mx`Nۀk"ՙ£j35<&0(
`yI0Rm9he{f	w#N,XgΚ<D2̉;\)OjC+]
{[Twu[Ԧ>xfrϭ^
2z	6̮a>O֥G>Ɉ[^bD7ͷ!ʚ[k'&ş,Yhp
Ԙ=u2h8[~A]u9fP@˱"/ҫ$C5˵OFw H9mtݖbnp
LyHa)!!S2עs/0^h6enߍ՝,I&˱"3!iQg=E)8+.[WT)\ۖF	g\hLho^ܛ4^c5Z4܆:ޤrpkEä31~۶1)ۑhԐ"x!cG;[9ŉ(y"gh	N
bW˅-tN)6D>ϕ-2N&bZK#{pVkT@ݸDHf؅9HVܚ~"q?]5*bD|68w:e`bV%Y<53KI	^߆Uܨ4ּw0$STVn.b
#]$aG{?\տ2`L53͌w)GQPnry0vu|8jY:$^5فH	GoիOW,bt1ٲP7РY7tޔbwb?K:N߰@ӜNѲщ\\߬]דH4(*DZqbt߷?Op$G]ư+"ѣg !ٖhf	yo?xbd,l
LJ}٨Vhc-*}ʵ`bƼjdϻ%ޏbԥY4Ũ{FrLȗsl/:F=UߝaPĸا;iA$fhAR6Iz̼Cې?^^ƛZiaρf|fm0ǰn*r/IOiؠnT;_uI|Θb43&ܐ߾nާT?e*ؒ~ѧkUMѠwZ9o7*_ұ4 #߸@(<gð(VߜӉ	wo>eܢLs>UγJʧ-;y;8ֺȀ\`Wwc/֟Ŵ23޹ޕ*.}_Ew,Eט=uELiAj(q/FpJ_̘~ԣ<bKǬ!(ojaC$7Ipǎf/g`g$2e?I!s~pJ;l<f60	r6!fd߽jbýsv2ڀJhsŤ%6aʣxQ͛WtFW&C3WcBw'X9C,yB*[Ƙd-Ġ>=7$Ѳ@}t_>ClV;P̿&{Zc&05ʗCߠ^ˏb%fØ`2` ҸU3L4{Q!:$KMajo+cEgL`CǌŤ؆_;`(K4>>sadٓtџשBJ˝HTI0;@MY:$7xpT2t>Au^Cd2wz5hY3Y'4LOzGpeţ$e!<Υ9cPW
%fe#mizaCyqfp+ďȳi/z<*\T|`3ܑ;F|
C Os:P(~}M܉yXIˁcXӌ3c$V~ّØًΉ8uA'&r5uQG׍yɺι.Ak;}cvU@r/<	<)qNM Cm[Rc;Ŕؼ?ePN_'#cz,qQ*yy4p6ě~]IIG0ROcm2[{wv]G<ZgEՠ>%`gad[/mʏ$^QO0{qsķ
"LbkK
ɕygSǛD]lhWǲ6Vq"ܡe~rHafʯMcp{9 _wBVk"<"ZMJ]ltSՌnQ]c-NeiC؍y-ya`UYO	o~(̋**ioQb@tOEݧcQ(ͤrQ_)˖wNn4ewwՍ;/0|0?YwX#lڽX&9xEe;Kj-iW߉]O\LD7SϾ@H>1mMҹKv@<D"j+e͓[C0k]ӪWrFVwuKYu֮pv$ŠNjeigmОׅԼB4`W_/=_1_+=sEdD~(َx3ƹ;ÝG\{/+$ĠQw]H,L8|u[18jPV-c$%Kϓqzx-&՗I?cZ-"gpz^,lDu*,Չɯdxm+Ƥ_þ]U*,$xqځ,	MO	fW҇Ժnr(կ{W2sB{9`aQ8%v+@ݹ\dMȪ6O2W*vNl<Ǌۓ{-F/z7ߔO7U'	{!||PΥ!Z.%Emڵ/(,^͔YI|&u,rAF'.,ty |߫W0XX%.lji0F,=\33lۻ{iodd#=3^q=h7aXn4}qqWιо+sJacs߆.dKiK++g(e2)2{Toy6oWM5jíR\D}C1!_4#nUMyPw.hTKT3%קuC<Ӣ+bOl-a
QLE)[L`=N*_!PI.(a0[Ѵd'h;n'V
Е( 
H=:Á̢n@_do,{
ƲvY^@ZлXwG_|1n^.Fri˨Oѓ%n{smĄk6Qe{9s:6{ nӈދ7?QKI+!.٘^xVxO`Pwm)פHf
nVA&3ȵ~FΘřǥ߀qLA$l,ўy^Yߦ%ۀڸ`FzU;Rij՚yr^B%fmRD¨WM8O(\lp8l+g!ƨ!% W.P'i2CrÝG==%k_'s	RC0rΧ.cvȯf*5ο380HEܢ*%.hP>4{%Ճx-lʩkA݅51¶w׾A8N
E{2 U3ح>!Wݳ^TFԁ&p5LV|_ԒLҕ9rqk!qUt>P.mߐiӴEߨU|>/@ثކ;ZA6(Z-jޞ	fоʾ43Qp=<	b9Cm@bu,3ntk(7Y3ؠQ57bxP8+:	
4Ç?=Z4Fw{_>g~ @|/~S'w}42_D2g9UhY)rЯ\+S{Z7mѥ]bP#`܅	Ƅф1MX6K&paFHnkтI"f-0Bmt)x&ǚKzxL(&|KފtR5#B!vўQ@8Y)$`QO$@/^]6w<Ul3) A6	"<pwdcTSMu	xr~6$WӭſPU^pq]9]Y|#f5f)p"==-gl%ZZ~y;QrJ8@R	75<}ѓy}׍)ƅbn@17Ϳ߮;jWq`=/j>p`EQD_^ݠʧTӦ7PɐeMj0u.Ǉ1nXgcKA?f{8!pԦ<7[2E6@ЂR'xO%"=7d |`g:2L^"לWACp);Odʦ,ѝǐt!Bń`%0`XlA^JJފ=elQD̓8rW@Q_Im>nrO5'flKjiGɝâ%LͲˣ0,ױ[jfS5Dv1U,ngDNLNwioz#^"ܮ/zlUaYܥMO'_x,P^yJg{rL|24T' )wؘǒaFvg.U/!4yЊn\a}Kҽ2!7^ՄCcm3zaA ͘Tlh<W7FgC.,mWW1ԩ&m<M-*S,1
-|__#tMF&-;Mհ*z$BIzͮ]mс`BCx'*4fx֢>gu/ι4 4Yr!#43{\Ŷ!Έx\aOȩiԋ+i٣h;`ǡNڢo%M>wݵ"Fh3EȹGlAzٲ"sdv`o66/;!	S85:\01r>(D<+=n&/(z3]Huж:h`ֶ7d6	ȫdb]eS?P><>æ:aѱ̩DQykb-QUdU?IJ±qḼkЛz?SFSvl`ы2kGZbte'?Ց%ƍ,Vp8/^3N4yĕ(K5@^>D\A7&ے)[E`>L+!+&fIT4ۣ\a^+D3~TCVkXZKδ7	1MEoGOٌ=/њFqy6%];]zmwO5DH-cƝfIk>+>p|ģ.XMa='Mbv'HzOpVh:ȓ6ΝR/"
<
5yۥƯ%Yu~OJ?fKxVs8qu[|7ˠd1ȳ/zm&z&/5ן2fQŭH-@5c++
ƞN͐Mtkʮ͸7Ѧ-ɰkƙL=ǳmcx*g^:Ѡ̍,"#{0Eryu)É֡c_I ٝ+g̊ruVz s%j3l
Ҟ5}z~'h<)t%}KODO*6NeՃy .yݧU|0*ސ!XV@&_Bs%џxrte93iQr%IX\BHXxڸguU .N!0k)M1׭:,E]?$ ׻6Zr,9@]w+`"Oz?|tBEڊyRhb_&iw_s2:*LsL`eݠUPzDc+b]Qy@`ǂ?roCzSu=z;af/Zo4[ȑǩmiPH"kx]կÈ5}NTܕ__vBg\M_!wy(&hQKWl/?rb4.-F|mW[ҡYˌEQT*^c5:0CԜϋ&Eׂ."y(oW!#a&7H~fx+hW-
>,s\*\n=ӳjw>X
4\Cf]D֜1Wei`6Rϑ0/&{g=ZXv$["P${F6(ZٿN0oraSBǜd%FB5|"|>k'>W=۷(@G`vhmjLfP(B@O+|sC`m1+̌K'X*v!^*D}.܇-GIJֵUvDF\˪͟0>""%#cԧt´km6MDeeߊbgonߊ4X׀hɥu5O5ЃZv-3,Xq	bq&;y*Õ0V9IPR+s<;K6FծI)I9oPYlB$+͛5aIy@<u=OYAp#j :{ɌYۭ՞OZsΕ=}%WL?wxE
:e-ק3,dsIV*@ք۽{,޵ǐ~L	sӦ*߉&TQBhjVXTn\5Ķvzߞ[>o!=ʣʁRKJT5tľw[:cݠ۠OXm%QظE#cmsoCmu5м1Z5m9oAe<9ӽ-
mvr_H-ϙۨnjԥʠ7o;̎М4N4ˌgZ|c~|jչw"o&@֓ϬqYO8]ܠkRdkڿ!RH~[n*aY̹Uc}wr:0glvԙ?'N4O_PGL]Q(R_¤cWo.\sE=]w&UBlO7:=BU',Dބl4dHG\&0mHխ}[EJӗ%k]YQqZZ!yU^xIFR8]YxpwɖF3F<?42ؓd*7kVmP =58{^C2l=ن|5-!ƊTΐk5Sbf2wЦԦ0^ߏ=8M4aКkA_z,AY߱9;t!x]9#~}0Z<Əڞv25=(Ćށlhp2*B֪h16ƻ0r<p_~Ŕ6lU2\AoS=@09PsыƢA"vHTOH\.^IlӤwi$T ʁ+0)Ih%ϑMK8blZ (D>&DdrE@ԑqٹ+t(KY//}qְٗ*dOn*q3ZM(~^(=w٬(hVFƗxKn)2ϜqHbj?Ƿ>C5dyc`HyA%E;~Ff߸'v,[ОslJȁ.Xڎ/}	pOi U TWCl7'Ƞ(и3A!l&+r%Do< KEEIIv5c,3^jrDЫZӇ185a5ע3R%</͕ǏIPӞhW}D2z[+ @aN6UREgM:rƤsUlo1y]tgt+'v30pd$(0=pPBC	!3ZʝǓX۪w{$-J1(!fY҆u2=CT1=O2P4'}!SAQTDcs)[&Wmnu)Ѵa#t#O9t
S)sp+#5bu~ڟ՟}+UF>fL?*DG8EϺGϛmھҭ(F-C"[`ďgmT_j~wP;+UNO6'Ջ=i	7t,}nό҂GNw~s"<>cfGy7d!|ًyO5|:NׁsP1G<%ˉ_;THʭ95(->-~:1ܤx48W{,{Q
ėDnoFy?n=TF\:܍O|l3=:jۮ9Z^8ZK#E0՞ʰRGc]QߣUɩcصjw:(^Q	PwCg[|T09|DS[xl_2
A*iP6'VjB͝%_W 

Y8lR2;~b@m*F۷\ߪ0T7QW9l{xa`0$l?~ݻ+}dzڣ\"vQ"#6~M>8-ɹw7]!yKAKĔA:Ak:K4x&:ʾZyǉIݸחi7  e52.@j<+yu;E3csҜGW^>Qƈr8ϗ~HHP(٘2^āRSf1"L1rAGX2iQ.ׯɸ(?=<<ID2ah	2l+QP`a":ýO7J3ʁUϊ,_=yhGkn}<S^	:w<DD}pHF@%:ƸDgC^e70Q$Rt]k_ɊHQCUmh;H9QHi;m?=NRt]cpvp'e(+HpMk=nca]K8+fc.BXOIX45D*#c|;ceގ]/Aonrnږ$ߜH9nɔ|I^hKU͑P@WEoQvpѡjSmp_m|O<"t8Y;˧7lA.~(@sr@Y1_hǕD{/GaO^Fk۬#<`MΝ,D+{d].6@8|p?Mso(]I1lMG:WXĄ*F$3yADf
,ʖB&y3Ր&msFu{?ȅ~1p-ŴE2Sxe=|m/XeckoE7*=sM݀nމrMǶlϻTVb ޖ#ҲA6"y _kn`9(#7wqsMik_Xuڅr&eeu5%:RӅIáh؊vmrm:nbؾ۹bn9d֐͗T_Wթd{˻8|*?cBYKgiVui?0ۑM%NfOD,)9yǢǱ߁Љ`SӓSz*]_Ȯ`2Xe#_	Qfωi-FBwe3>%MϤ)43
.N˶XӔmOpWn`'tdg`[!'ڒeĤ#jF$E]@
(ޟШ{ߕ[)Gm
h+XXݙ#WN?+DȏjOB=0R:vft-ʏ{܏0%5߿
-yJ		}I0s>JF[ cAdĠdWnkԇ ?ȄmL%`k1q̛Q&~ؐ>x?|4ʡ0OWeڡ^Nˎ9GډŰVʱ1iؔ
Mʞ3B޹cĨ|صCU%|WH'70ݟ6?02lkEՀHۊQs8Ҡ,OD%uԀ%3UA_M*۲nK.Sp6	œz]r(.ouܐ[.a%ar]J5؂ǧC?6֖W"^we{Vd@k4|[@
9	~axX'/	ٻR.:nv'ṋOAhqM	.gd:B*| t\ I`մ̒IK_stGjj2NY#ՖTZcpINɳje~0Jf3L܏$نѵ/.j"g@C4NF,"&;ƐEo655`u/Ym<!jlٕ2%pF8ԸʅmSmZ
5014R)H݆FDshޙηqQP 6߄L3S{@
lDaͤTsb8̛vQsOW\R'HڅsmeCkx(΢ -:"uqEn9,ȦB̩Ԛһe5xĽx\1]#j&cCےɬ+wHڊVPq޲3}aIWǲrgXȰ`i~ԵٳMֶqE+aNO(TӉs K#(-9BaqƿѦSD'Q/0
c6c"vPR+S6hǹؔboSsN2sjʗYOziYpbkX8{n,؛5CI]շj݆Z5H^-[X*@^{v!Ɇ :t`O+<<wB/ &jG#"6u%b18lrw>+~z1K_qnp}&ZqXfA)_Wh7du0?;QXѳ~;E.PʏZt<*s9/<{J$R=۶nّXUq!ӤB^h[UYBMHBFm@_/R1'ݩR\^$4UIh̛`ljո8
94Ի!%g3S3ȧÕG`2~cXwmإwC3̓QUh+O>ZnÇ$IKxPT$d]^GhOfCB	@߰Ԥ<h<aD
rYA.yl]اί>տO~WBLJc2OGs<%U6cd}91Ѕ1XDq~g5*)%(NƏ92~՗4R?׽Э6\2(nH`nL?Qw2)Bbi$9fʛ 9~֨9G2@O6f^a7-kK1յZt	Pڢ4Km8.eȕpjh~g$>wb9[%IYC&I8Sa?pl$($$ҸYvphzoaEnHL׉SBwDz	y(MΥ.)qѶG&1c0G[0g!eKlo#X't(G׺>an~w-u K=gZ\Z]ոϊ9Df/D&|޴P{HE2ͱ:Sn"ѐ"ܫC:d(C0o()\H[GǗi5EA1l<?|D98ʏ!l"!XѵK`ۏ:Z}ZĵڸW>*E!@>j gWÆ*Mb+&0Pa}ǒȌKCLܖ;WOGل\΋_cu~#ˋMD2|kmKz+M3u'&_S́_FR+*jŴ9*'ѳ܍8A>O6@b8]Kn}%%Lİүovv.O9	Qe_91t=9,ՙ)HbÙ՞ŉ{NƔ*L:weI[)h:JS@mOEqSPҡ9>0OԀt0U/iWyԯ!+ 8ȵl<ǘ{(PÅT.>`ŶdB-b܍a
"(ߋDƉz$1@O2Υi!Ԥ25ܢjP&5ʜ݂qϚ@6аaO)j
$Z3eSlOQƬH'5IWH4X~U*hůR܈I!:oHٲٗ{X} tJcJO܂$ݧh(ԯ9Bۢ?[}|=uq 7zSw=&#",*&ŦW߆IԭΠr?@#$,*Y~EVzUџR!9E,ȯ/=eE߫Rm/]4ӄ˟/;y70@"9E3PKp8>zUAk)YZbw͔|B8#j}ˉMՆ)	 3fӢi޸Lhm
*I4qϱLQmhjU#BA.21arpe/qm|3ɅLRvenbBzta.@Hy'N^E$xNߤLIˬ]1iq&6	{N@qݯkS̗Ǫ*{0,H6Q٠2<9JǓyEՋ1j/Ȥ~՗m"x]ݴjVstȷ	n"z'5@I2)9`B}#*#߻ϟfU~D2ҜpQYc۳Bs}׼I8H-xyhq'y'ܭC5	h+ޏv{(#{|­}TQ^E43#i/cJCKwا+=:m;uXp͂߰yU3
Zpv4XbGJE>xci5ӿA.:[yσAT8K11i=^CfQe#"xӤKR9d%qZVރȶ@w@wDACpj)ϫߦzQ?at!c%&aI4DƐGҹ#7UeyPOOѰYaX|TS~gWh	u",s8ְW:`5_QP^_ukOSLhTY6z?Φ<ΦDV"$WȠ!hZ,ʴkT&YiG[W\Dwe76:]Z,q|"6"dbv&S
'|ո;w_^iz5)UKwqO0NIU/i"RB\=rLς۶w)'?ČcG/8QNBKcs@Nl1N1(nemfڲB;)Oxti^Ň`_ıø4%}.֥"|247~bs"@EuDčZ=qʜg6K'?[a4_O~FoDM<xį7DkVظ=KVolq+Q[͆-M"3NH}s	D9vtE0;)ʾGH=jhЎ{?ñI/W U&ߔ5ǔV*ܷm&gi[<.o̭<\cpo,ipD'xǵG3BP'T Ee='|+	Y֪8	ս7"`Zz|Uݕmd״kVÇ:1cFVf3xfܒ=?&QRj
exS8^!m<-9I@$mfNW@?_.L}$!Z`p1	(=89p|XQl+'~.'rӾB!G]Y͟8fɉʝ~}ݺ\^޵TQYk -cuSACEФВ\̽Y2w!a'Knl wR߰-26oϊOӤv=pltPGGܺY&1ė4ʟ0]
tD/wJ+^VKl)̨m8;J)_SbH9P$\Vv!hikշ%6Sϧ]9uS+ܾ6#aSךw!
tԻ:9LR(kbI{p32r *S8FY8/._%BWD9yyж]ĦpG5%OCҟF2_
RϪ2SD(aXv{*DHCzجhVoݭNX2wl*mKz;Na9ĖGȔX6ZkFiR:-D+kпFS]X[tQj?zS*PbDRNET%ԍAõdʨBb9wS[l.*Ґm&b0{9WYfrb=kƧCڠBnLh\ơͿz֫mWCb[i[bGV|UqA'	ÞLҟN]`g6VyWD{ݪR
y=0ؾ=b?\'σD9x&F\,
_BCRevѴmA1SJ';^qlQ;܁ԜWc3g)IYhϗE\>ɢ#J2n٤[@~S'Zޤ|*Oq}?t׈bPU]c.p48~WyT͑Lض)20{(~Y j8stIˇҀcN@IE؁]5]Gqc%@qOޜKd~Eޅ>}Ɇ#D(;^&d3v,Y̅dd;7Dbٽn=fG@}DlѼrr@S2}ϐs+cڇuŷ.vQ0/N4GaB+1ñVֺ1V3ҕ
hUm˻SIetE]H
Eڌó;VayߒIx8(PN*DOVQ'PHVf.Dϕ{ {^wn.'aQ}jITn^	
Hvj+?ߝ7|&ѻHc]^=)עρښsdKܠJAswP,/"Q0jIa^O@Bx?}"TUE{[lKnI$Mh{%=$<

єs>@7[W]XL5+ߎԺͩRY9Tʂmk@h-]o|5wLNHy+ɬy<|(D|1ƈm2S%!C%TѺyƜ&gs<͑HѣqQOf]W͟Gh*wACśP450.Yt}~¬ڀn b)NO+hbԕː@,/ΙD! p'	?[uLfh.|A0ϴGt'ϡԋ:h y'&B>̳EedZD!\֣Q<\ހU!S
Mlт	LRhIP3D'`ׁ>zb:f̽yFZň|~p|b}s؈qњdtG]9ļ6ޏXAѴ ljh;&VlD>nP4xPh4XXf'סzwdڠ8sڏd1qtؼDSԹ{˙*f0=X<w}NT[(XFWTՖЛ";CݓZܓݏZ&y@b
u/Dݱ"FPbw61ǌ)JpB:C*^Mɲ4|ؤSPBXPGʋȬ)͝3yPmaڜ"~Y:X#,;Źl9`U9uDL)#;r/%̽l\lT߶Dxμ_N-1Hzέ0\iy;G+Z]ȜAA/f\a	"<W,QCLo/5UH;VuON;nFИpط|V՟40Iuؚ;-Ҫ]]k|7ry^*yZ=F|=fnaQ@VCґqfAO
h^nڿwSnf<i+e"@r-@5%ŕ0.bK9ŔKٹO*X5ژ_ؕ
Z!-httqi^U@-j30	Jܪz%EcωѻA#%̓f0UIYXۡ 5cߧ^fMy9|!'[9̴xpmx*͒[KV*cxvóѸmw	!N6A)̒ɀq?7J:Q<c^\4ys1zG_<5~lY2#3-TBڄ	IߞS]`G8=2}cYA\8یdw{JPl38ܦȅ][9#)ؗ3'f_FނYYUݩF,SO4́TߒX(stW܍ʪي@{eW*?}ŗuxwk
AR5Z"ŷU4,+Qh;JIXgá9۴V5ۑTZ*g"UqʢdPs˽Z`k72i5{'zԡG+*BSAC++Wz9k;5ýI^d2M(y9Nu&}ZBL8$ϏGR$.#۹Ԕ?$')4auI6c8\{K%=/۹cbeKFμAI=֠YМ*ύ:%}6?Ǩr\j19j<zBЊٍߪ8zpAA9Y62X	#s"?N}q~@`C@NyʁKM5͈G0gMlL03u[,c(pEHֈC}ۈb) 9`/"12//pR0aˆSύ{*J7gE(p%^ڏ?˛]zF#K}6C=GO1>OR
/79(È%ʂsyO62v+0wɮ=<$`2M.OGu͏$WQֺ:>y
KC|fRtg*bqZof˧M/5Hw".5XZƫlC
x@هV
^5@?5pUt:ta|([SŪ`8Ct3v0c\ U)(kQdru
߱[aW
3ߵm؟rCDRүҬɿKfl=	;I(64l;Я))	vU>$x_}=6(®dy4~ۭ7Mܶ}zxL [~o	HUr-Yx4f1k1v'8VuE}m5J0~Eɘ1ҦP0`w{	WJH=ˊǮ##.xk[;`͑VD`DH
On>vn<i0!T}.ݰ] w!zf/`Çlȥ!BٔBI/L3\m޾ىQ׍E5U|d111ro8	(gݫ:&kVV|HMb6D7-bNlI_v	ʠ^"!N_E
ȁco~qp4m2SƷ%_:جk,بPJkpgE]0| ~Uc)ko@VAǜ܁R`<R`dMdkř@ΰDԔ?ԏah$#l5AKQɚ)	pƥp5F@:Eˠ!&(-Nʲ+dCӭ2zâ̿-wgBӇ<I߻/	ɘmUn_~XQMag!J?ؖFa@t{ʹ03K%{Ũ!ā.Hhн?͚>M,g,"j,<0ۙЏ+٘(/qSKn*$ӂV6&(vbPɁLك<tA(\R72am-7Vv*z1ɪ}=w4mbx6J[+hm%A\3=toHMSpZg
ɔ!FU;wicRZuKBS~@-lĄ-b n0x
{pޯs}]QuD͝po](8F4'k9ܓ5bt<jtWoa+ g!ؘIG
?ݦӇ`cmVEn*LۺH_>*>Rzb!$ѣ[tcҎ0M3`qC	n$Ͽ/\TΤ[bL%c}CϢGg)a#ۏaF(veȊzH.	v
eT{U<Js9i">3K;Z,C=
ƕkYKuVq;uouԳ3]"&U$9wFҼG#q[2:hׂYU1n\X`ޘW"z'k)as|AEi7lG%g>՝|cGưpfzaXy]۵̙q\JC<mUo47ݱƚ	&MNf`w9z	mZ4WHB7l='ʹǒl5iܝQ36F4_b177A'aI!vu#F?au[5EAM>ƍ͛%JD199\߻8WbjLޔG%9ۈQmOe"zl͵+(t}=U12٭؜D]L}<fDqOcר%z7^Zڌ~ǥDzZO	ٍz^TinHVG {!8j&?[SȄb'8_MoGFb}٠RW*^.0PN8OK8,In[́\^M٘?g\Ц(kAx˽¿9^nwkhkoЪ@x3P9Q?(E 1UȬB6p)dlق
F4fYF,-B8ݹCΠžHÃPAƼ=
7bTЂFt1-j^TEPS5sŋU6 /S[iֿ6o^T\ѕ?o3,QֲģM«9R{nuOvAxК*θHJd=u'LIKB^lXr`./\ko8˧_0*dƻ܁/#+h+eέZ)5%ZCӆεErCpF}5h_maY.^n=.ָ*Om;!^"&Owނԑo[kTrDM~z%vqCe!f˴t%0A2l`bHT-ϩ+'q0Dn/LO؄,cߑm@\Hh٥;ĔUjrR:n۩a7,`6M0L٬46ݐ8WS	ߣ	RqȰ2.xWNaԴYǽ;3#$W^2Wj\LCfȁŠ0a4g{M	!ҙvJ$8g{գvΞwE[7(N˧-ި4}} ސݤMnk=ρxWj[nǜ3X8?_?TQJ\w&g
.}h7sĔkGvdl4wVaC6+I=J*VAǀ2^bZP?HKc0;A_]n6m)J)LEFkaqqAs]"lè-:8͋Rfae`u*`צ[i017<?ָ$$%.QZSqE^fJ6ԖR5mUΌ((.n<Ct~8'ٮ4RK.޹:n]/)$qZoA؍X$STu\}{ԕ0<Ux~QU.j4ע_ږ3dA^`Rk;/oϐ"kӫr8-Q-QV7T	5@>~_ QGI3A=މD#T<MInU]aQ1ԯel/PeڵȢ |Z3Ŏ99>,1A g>7zdx'QD6؎)B)ILVΖ|_qJv.v2)B6~8`"ştY":5e3Dlsh_#~T:;DJڿ6RM;תbyr!E>m.U/|K#\3ɹM8Ŏ&>y"iK#X[&Uo.(XS\EЁkȧTaJ3׶Р7_/DU{)M2c/0 M|3s{[VM5}Lq;_ԤW_r#mx2wh^%߳Ḅؿ L[2l	tt`qҎe:4ż;֧VOdΧ2Z	9э3U!ʑӐiE +@t'.yZ<B}vHfRE1ܱ_d6g)jLV'jt:\\q^٬ŋ6a$Et_8.Slx|pn.fΕZ2E΃MVClʿ)5CRsS4Šh`%REɏX\rW(g!?%}/#[lF(A:TrYbC3PkCs>ԋ*o7N@8y\gj$.vC.5.FHVX_?	~?zQ%V`%]${/6*V.ɛ<SGi<i dJ__5vw69e)ugHG!RQ'҇89oZMab|wfg+[w'QQ@^yo ؙvI1I,>DeqT1ūәOt} e']ĿvٓL[>L5pEpӅٙJ6`u1y(Mf,cHat{yKlab_47DEە#zuJX8K:zjօ˵e[?.ѹqd٢DV^|TT|[ڛjO6y
&]?E'Vi8yr(یRfưԶW@Ԥ	2֯V8<F[)x*łz2c)==ΎΛ@gMOt`|[nz6*U%)qTPp-c۬хkBT0}Q[8 m",ze![^XBSLH7\m"GňbqA&?e	k|ԩ`41$}'6u6_u5;x(W$}TX;1]Sir&V[pfN!"҆YiI>'1Pp"bHG/ttѰ5r;DQw,{ر#~a4/ѧ*`>̫[4S8r`~ٰqmW8ZN5*j\tNE\:sd%v11fɬtqj	 	(ވՠzYw~.cY{óS
T0y;^\>zM8bS(o@ tu~W]<W\!"QY	!{=6^Ϫ,V7aw6KP~osxSG5au?~XÔ	pS1-@&#HBWwt̛B z]1'[a(5l4uv^5X[t) rڤ;Ӌ"^i)P?iS;+$߯/ӯY%fhsW,rxXr/qۛTOlTEz݋s3n8*̪Vm}n>2Pz#6'ْȼ%
@2a.ٽˡT+ўF0aK\9uYKǺ(2ֳ|da"6qX3@|	nWTiNCOʪ	3KԷ2kL-Ks.	_8,=^*zEAUR6&l9d{>nRΘ|
΃a`9E)`PVK<(K4 ǈpAcE[5i6
iYT-Xfwh?F5v۵ʴͫ]d|ʴe 5-ά`8V"ܼј/!2т'#h!'xBW$p~Z'/qHFZ)0Uӽ_faϠyf,"֎߭1f$7OP6}%]	ѿRРp$^Feh)Tu,~3*>` ٚ	3?3We51JGצ~Lo5cz" ojB)Rio0DPfCTk1~tU`X&Ǵ\7dIj3l`ÜY|R\-M5ى/+QDaI24hUia(I"L["i
d=.@ϑ۾*Öڜ:nEVޖ^.jĢ",vUۏNإl%={eG]*xv\i%~5ۙ0T14Հp:zTxR.ǉq%&C8E/ZNNWv0/Њȩ+df*n
H9{^zukx3`#aF[ڔ1y(rHiO"B*((WazѾɥ
) K.2.
o~(n԰(A| cݰөosyȍ1=Rv:IJUt5h؃)MQX`'Y1N>C{P<lwRB%7wм׌_1ܼ{H:w0(ݘ-taɾzŜ=:9v9-ז
SeABV(V<mo{b2ѻaAyZ8
z\;\ol@{\+xu1.qٽx++\jR6gQǝD-IAy/ë{s4ao[tT3݄o;c=h,KL{w+ʟlTmՍaۄ0m~Q\Y*s>h"7*ͳz85ZʹGҲz:{fj!RCޱODN;RԼ)T*2BOb/YH<&mG1]	,:N2`36?ۡmL2#;2y#27Ik.!K*'TSƑ	5u;2_V??Bμfr+vlyQ1`,jG)2BHrJ( ϶Sf"s{}%ݶA,;"ͻJ*an]l`]9=txih$ߙwLC>hNJw&=I&>+~rqyrIFLü&UϦb1Z+N_VsRȬeġVO7eyӬ&K.S`Aa+p4X4'Ͼǳʬ{:b'Ħ"iXK{DgŻ`kەL6Cc'yN,2L+e?x|Z1UKWo1֨Pp~
ќGv.d\T4GV٥0 RnE%"IfXX<cEWuc#299&RGBˢ҅;Rь"PMAy҃jk9)Ϣ`^qĥ\g*X*#hm|-(߯hV+~tŪ8_*+sbw}?6^iRCWO'nYNFn%D͌RZRO!ЀY5le?!/VD=n@W&:Ʀb^³eȈ>;.Ǫ	}<ŉoe%nIvTv*vr*Gv"Z~`ȼ]ԾV':<ԛj)6oiC2נmn;)iEVjޙ"czx$Iy|ՠDn#\3PXΒ{60`ޫgqU]qqt2B-]Mvhp9<|/	LW\Xw	DYS^$EO-E@hY}"YT3%MzmsNӭVs7O٫ vIp|W5Ө*P|ڭyF4(LnCMM23[]M`]TvPUSj/m]wHۨOP,:]uׯ%n)AEn0u'I*ʮW1<GAږ*#CUˣse|gRw4#c}3i:%W?B:mF4|>jյނĊߔRqx_bNi>ʄ[Xֽ'ޗڔwRblS$s\ǯYP';&q};Z_3IǑC3mh7ٓֈI-D:בA,̂a&>	-U8qj1b	]ԟ)݇Yd* 3j&ܚ+)bU?M*
4ɱܲqmngK
u:-dwWRL:kK4ķȗ+p)JaK7 ~vʐQ'pFS(8iMوYNX,Uޫ֢5Y,@wkl%OBզ<,nM"]GUrOYvbG]،sqE%vN0eIƟ)v,dHsȨԯu54sdap̭V͋V̊MX*
Dg\FvhJp79%"-
3wFGW'QE)k1>PHWQ.)o+ױ;k:cY
UHx0-ԟ=\/:|_zWCk3nw{@UKgzw_yM\zbvWbˡ{C 8gZzFrj7>	?<Y-]ϗJkQrb2̵|[,/Tc:el]-|҉_YIYki(N?r|ÿ2/˴q,p=#%ZXTqgZje_##ϐoNNEݻ!]W|η~c>B07+ѩwL*Lɷ+[+f^3rtO)~";
w ad*cB="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";w i J=0x0101010101010101ull;w a L=128,U=32000,be=30000,P=29000;w F bf=-32768;w a X[7]={100,320,330,500,900,20000,0};r di(a b,a f,r d){k b|(f<<6)|(d<<12);}a aK(r e){k e&63;}a at(r e){k(e>>6)&63;}r aB(r e){k e>>12;}z bx(r e){k(aB(e)&4)!=0;}z ag(r e){k(aB(e)&8)!=0;}z aW(r e){k(aB(e)&12)!=0;}a b4(r e){k 1+(aB(e)&3);}
x a S(i&b){a d=zz0(b);b&=b-1;k d;}x a ah(i b){k zzp(b);}aZ ci(r e){c(!e)k"0000";a b=ac,f=aj;aZ d{ad('a'+(b&7)),ad('1'+(b>>3)),ad('a'+(f&7)),ad('1'+(f>>3))};c(ag(e))d+="nbrq"[aB(e)&3];k d;}i b1[64],aF[64],aG[2][64],bF[64],bD[64],bc[64],bg[64],cx[8][64],bi[2][6][64],bL[16],bw[8],bM;T bG[8][64],aE[64];a c7[256];D dg(){memset(aE,15,64);aE[0]=13;aE[4]=12;aE[7]=14;aE[56]=7;aE[60]=3;aE[63]=11;
i B=0x517cc1b727220a95ull;a0 r=[&]{B+=0x9e3779b97f4a7c15ull;i p=B;p=(p^(p>>30))*0xbf58476d1ce4e5b9ull;p=(p^(p>>27))*0x94d049bb133111ebull;k p^(p>>31);};q(E,2)q(G,6)q(H,64)bi[E][G][H]=r();q(d,16)bL[d]=r();q(d,8)bw[d]=r();bM=r();q(m,8)q(o,64){T v=o<<1,h=0;y(a g=m+1;g<8;++g){h|=1u<<g;c(v&(1u<<g))ab}y(a g=m-1;g>=0;--g){h|=1u<<g;c(v&(1u<<g))ab}bG[m][o]=h;}q(u,8)q(o,64){
i h=0;a0 n=[&](a f){k f>0&&f<7&&(o&(1<<(6-f)));};y(a f=u+1;f<8;++f){h|=a6(f*8);c(n(f))ab}y(a f=u-1;f>=0;--f){h|=a6(f*8);c(n(f))ab}cx[u][o]=h;}w a F[8][2]={{2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};q(l,64){a u=l>>3,m=l&7;y(a0&j:F){a f=u+j[0],g=m+j[1];c((f|g)>=0&&f<8&&g<8)aF[l]|=a6(f*8+g);}
y(a f=-1;f<=1;++f)y(a g=-1;g<=1;++g)c(f||g){a h=u+f,b=m+g;c((h|b)>=0&&h<8&&b<8)b1[l]|=a6(h*8+b);}
i e=a6(l);aG[0][l]=((e&~J)<<7)|((e&~(J<<7))<<9);aG[1][l]=((e&~J)>>9)|((e&~(J<<7))>>7);q(s,64){a A=s>>3,t=s&7;c(A-t==u-m)bF[l]|=a6(s);c(A+t==u+m)bD[l]|=a6(s);}bc[l]=bF[l]|bD[l];bg[l]=(aO(u*8))|(J<<m);}y(a d=1;d<256;++d)c7[d]=lround(log(d)*1024);}x i aC(a d,i A){a u=d>>3,b=d&7;i f=((A>>(u*8))>>1)&63,e=(((A>>b)&J)*0x0080402010080400ull)>>58;k(i(bG[b][f])<<(u*8))|(cx[u][e]<<b);}x i az(a b,i A){
a d=b&7;i j=(((A&bF[b])*J)>>57)&63,h=(((A&bD[b])*J)>>57)&63;k(bF[b]&(i(bG[d][j])*J))|(bD[b]&(i(bG[d][h])*J));}w a O=16,aQ=32;a cR[8];alignas(32)F cQ[147456],cP[192];w a bI=144,aw=2*192+bI,bJ=aw+2*O,ae=bJ+aQ,aR=(aw+31)/32;typedef F ar __attribute__((vector_size(32)));typedef ad bh __attribute__((vector_size(32)));alignas(32)F co[8*ae];alignas(32)F cj[aQ][2*O];a cl[O],ck[aQ];
alignas(32)signed ad b5[O][aR*32];x a dt(a b,a d){(D)b;(D)d;a2}x a dk(a b,a f,a e,a g,a d){k(e!=b)*384+g*64+((b?d^56:d)^((f&7)>=4?7:0));}i dm=417939992ull;w a bv=8+aa(O,aQ);a cC[6][1<<20],d8[6][1<<20],cD[1500][6],bB[4096],cN[4096],d7[1200*192],d9[(ae+2)*bv];z dl(){a p[6]{},B[192+bv];i g=0,f=dm;ai U=1<<29;w ad*W=ND;a0 X=[&]{y(z H=0;!H;){a j=T(*W++);i G=143;c(j==13)a4
c(j>127){j=5459+j*64+(*W++&63);G=1;}a5 j=(j-1-(j>13))*143;
c((H=f>=G<<32))g=g<<16|(f&65535),f>>=16;
f=f/G*19795+f%G+j;}};q(d,3)X();q(d,2048){bB[2048+d]=a1<ai>(U>>14,65504);bB[2048-d]=65536-bB[2048+d];U+=U*((1<<30)-U)>>38;}y(a d=1,m=0;d<4096;++d)a8(m<4096&&(m<=bB[d]>>4||d>4094))cN[m++]=d-2048;a0 P=[&](a E){a Q[6],b,L,u=g&65535;ai h=0;q(d,6)h+=ai(cD[E][d]+11000)*(Q[d]=cN[(cC[d][E<<9|p[d]]>>10)+2048]);L=bB[a7(a(h>>16),-2047,2047)+2048];b=u<L;g=(g>>16)*(b?L:65536-L)+(b?u:u-L);c(!(g>>32))X();
q(d,6){a r=E<<9|p[d],&f=cC[d][r];cD[E][d]+=Q[d]*((b<<16)-L)>>14;f+=((b<<22)-(1<<21)-f)*2/(2*d8[d][r]++ +3);}
k b;};a0 R=[&](a E){E*=300;c(!P(E))a2 a Q=P(E+1),h=1,r=0;a8(P(E+2+r))++r;q(d,r)h+=h+P(E+16+a1(h,31)+32*a1(r,7));k Q?h:-h;};a0 v=[](a l,a t){k a7(l,-t,t)+t;};a0 M=[](a l){k a(sqrt(l));};a0 N=[](a&e,a l,a t){e+=(a1(a9(l),t)*16-e)>>3;};y(a0&l:cP)l=R(4);y(a&l:cR)l=R(4);y(a&l:B)l=60;q(d,768){a r=d/64,u=d/8%8,G=d%8,K=u==!(r%6),b=!G+2*K,I=60;c(r%6?r==5&&G>3:u%7==0)a4 q(n,192){
F*S=cQ+d*192+n;a*H=d7+(d+400)*192+n;a0 J=[&](a o){k H[-o*192];};a0 A=[&](a o){k a9(J(o));};a t=G?S[-192]:0,V=K?0:S[-8*192],Y=b?t+V:(t+V+1)>>1;p[0]=v(J(1),2)*5+v(J(8),2)+25*b;p[1]=b?0:v(t+V-2*S[-9*192],40);p[2]=M(B[n]*2)*4+b;p[3]=v(J(64),3)*7+v(J(384),3);p[4]=M(((A(1)+A(8))*3+(A(2)+A(7)+A(9)+A(16))*2+(A(64)+A(384))*4)*4+(B[n]+I)*2);p[5]=v(Y,30)+64*v(J(128),1);
*S=Y+(*H=R(0));N(B[n],*H,40);N(I,*H,40);}}y(a&l:B)l=60;q(d,ae+2){a f=(d>=2*192)+(d>=aw),o=d<2*192?d/192*192:d<aw?(d-2*192)/(bI/2)*(bI/2):d<bJ?(d-aw)/O*O:0,I=60;q(m,8+(d<aw||d==ae?O:d<bJ||d>ae?aQ:0))c(m>7||d<ae){a*s=d9+d*bv+m,Z=o?s[-o*bv]:0,K=m>7;p[0]=M(B[m]*2)*4+f;p[1]=M(I*2)*4+f;p[2]=v(Z,60)+128*!!o;p[3]=a1(M(B[m]*I/160),127)*4+f;p[4]=M(a9(Z)*16+I)*4+!!o;p[5]=K?m:v(m?s[-1]:0,30)+(m?100:164);
*s=R(d<ae?1+K:4);N(B[m],*s,100);N(I,*s,100);c(!K)co[m*ae+d]=*s+(m?co[(m-1)*ae+d]:0);C(d<aw)b5[m-8][d]=*s;C(d<bJ)cj[m-8][d-aw]=*s;C(d==ae)cl[m-8]=*s*8;a5 ck[m-8]=*s*128;}}k 1;}aN av{i m[2][6]{},A[2]{},Y=0,n=0,b6=0,bn[2]{},bW=0,bU=0;T M[64],v=0,b3=0,G=64,aV=0;D db(){aM(*this);memset(M,6,64);G=64;}x a aJ(a b)w{k zz0(m[b][5]);}x z cJ(a b)w{k(m[b][1]|m[b][2]|m[b][3]|m[b][4])!=0;}x z bN(a d,a o)w{
c((aG[o^1][d]&m[o][0])|(aF[d]&m[o][1])|(b1[d]&m[o][5]))k 1;
i O=m[o][3]|m[o][4],L=m[o][2]|m[o][4];k((O&bg[d])&&(aC(d,Y)&O))||((L&bc[d])&&(az(d,Y)&L));}x z K(a b)w{k bN(aJ(b),b^1);}x D c4(a b,a j,a d){i e=a6(d),g=bi[b][j][d];m[b][j]^=e;A[b]^=e;Y^=e;n^=g;c(j==0)b6^=g;a5{bn[b]^=g;bW^=g&-i((0x26u>>j)&1);bU^=g&-i((0x38u>>j)&1);}}x D cr(a b,a j,a d){c4(b,j,d);M[d]=j;}x D c0(a b,a j,a d){c4(b,j,d);M[d]=6;}D cG(w aZ&Q){
db();istringstream U(Q);aZ al,P,N,E;a h=0,H=56;U>>al>>P>>N>>E>>h;y(ad t:al)c(t=='/')H-=16;C(t<'9')H+=t-'0';a5{a B=strchr("PpNnBbRrQqKk",t)-"PpNnBbRrQqKk";cr(B&1,B/2,H++);}v=P=="b";aV=a1(h,99);y(ad t:N)c(w ad*b=strchr("KQkq",t))b3|=1<<(b-"KQkq");c(E.size()>1)G=E[0]-'a'+(E[1]-'1')*8;n^=bL[b3];c(G<64)n^=bw[G&7];c(v)n^=bM;}x z bm(r e){a p=v,I=p^1,s=ac,f=aj;r u=aB(e);a l=M[s],af=u==5?0:M[f];
c(G<64){n^=bw[G&7];G=64;}
c(u==5)c0(I,0,p?f+8:f-8);C(af!=6)c0(I,af,f);
c(ag(e)){c0(p,l,s);cr(p,b4(e),f);}
a5{
i aT=a6(s)|a6(f),g=bi[p][l][s]^bi[p][l][f];m[p][l]^=aT;A[p]^=aT;Y^=aT;n^=g;c(l==0)b6^=g;a5{bn[p]^=g;bW^=g&-i((0x26u>>l)&1);bU^=g&-i((0x38u>>l)&1);}M[s]=6;M[f]=l;c(u==1){G=p?s-8:s+8;n^=bw[G&7];}C(u==2||u==3){a B=u==2;c0(p,3,(p?56:0)+(B?7:0));cr(p,3,(p?56:0)+(B?5:3));}}T F=b3&aE[s]&aE[f];c(F!=b3){n^=bL[b3]^bL[F];b3=F;}aV=(l==0||af!=6)?0:aV+1;v=I;n^=bM;k!K(p);}
D dh(){c(G<64){n^=bw[G&7];G=64;}v^=1;n^=bM;}x z cL()w{c(m[0][0]|m[1][0]|m[0][3]|m[1][3]|m[0][4]|m[1][4])a2 i aA=m[0][1]|m[1][1],al=m[0][2]|m[1][2];a R=ah(m[0][1]|m[0][2]),S=ah(m[1][1]|m[1][2]);c(R+S<=1)k 1;w i J=0x55AA55AA55AA55AAull;k!aA&&(!(al&J)||!(al&~J));}};aN aP{r e[256];a E=0;D cV(r g){e[E++]=g;}};x z c9(a3,a p,z d){a f=p?56:0,e=f+4,j=d?1:-1;
k(b.b3&(p?(d?4:8):(d?1:2)))&&!(b.Y&((d?0x60ull:0x0Eull)<<f))&&!b.bN(e,p^1)&&!b.bN(e+j,p^1)&&!b.bN(e+2*j,p^1);}template<a aq>inline D aU(a3,aP&t){a p=b.v,X=p^1;i l=b.A[X],A=b.Y,F=~A,L=b.m[p][0];w i N=~J,O=~(J<<7);a0 e=[&](a d,a f,r Z){t.cV(di(d,f,Z));};a0 G=[&](i g,a j,z u){a8(g){a f=S(g),d=f-j,H=u?12:8;c(aq!=2)e(d,f,H+3);c(aq!=1){e(d,f,H);e(d,f,H+2);e(d,f,H+1);}}};
a0 n=[&](i g,a j){k j>0?(g<<j):(g>>-j);};i U=p?aO 8:aO 48,K=L&U,b5=L&~U;a o=p?-8:8,B=p?-9:7,E=p?-7:9;c(aq!=1){i M=n(b5,o)&F,W=n(M&(p?aO 40:aO 16),o)&F;a8(M){a f=S(M);e(f-o,f,0);}a8(W){a f=S(W);e(f-2*o,f,1);}}c(aq!=2){i P=n(b5&N,B)&l,Q=n(b5&O,E)&l;a8(P){a f=S(P);e(f-B,f,4);}a8(Q){a f=S(Q);e(f-E,f,4);}c(b.G<64){i R=aG[X][b.G]&L;a8(R)e(S(R),b.G,5);}}
c(K){G(n(K,o)&F,o,0);G(n(K&N,B)&l,B,1);G(n(K&O,E)&l,E,1);}
a0 s=[&](a d,i h){c(aq!=2){i u=h&l;a8(u)e(d,S(u),4);}c(aq!=1){i V=h&F;a8(V)e(d,S(V),0);}};y(i g=b.m[p][1];g;){a d=S(g);s(d,aF[d]);}y(i g=b.m[p][2];g;){a d=S(g);c(aq!=1||(bc[d]&l))s(d,az(d,A));}y(i g=b.m[p][3];g;){a d=S(g);c(aq!=1||(bg[d]&l))s(d,aC(d,A));}y(i g=b.m[p][4];g;){a d=S(g);i h=(aq!=1||(bg[d]&l)?aC(d,A):0)|(aq!=1||(bc[d]&l)?az(d,A):0);c(h)s(d,h);}a T=b.aJ(p);s(T,b1[T]);c(aq!=1){
a I=(p?56:0)+4;c(c9(b,p,1))e(I,I+2,2);c(c9(b,p,0))e(I,I-2,3);}}x z cU(a3,r e){c(!e)a2 a p=b.v,u=p^1,d=ac,f=aj;r g=aB(e);c(!(b.A[p]&a6(d)))a2 a j=b.M[d];i l=a6(f),A=b.Y;c(g==2||g==3){a t=(p?56:0)+4;z s=g==2;k j==5&&d==t&&f==t+(s?2:-2)&&c9(b,p,s);}c(g==5)k j==0&&f==b.G&&b.G<64&&(aG[u][f]&a6(d));c(g==6||g==7)a2 z m=bx(e),n=ag(e);c(m?(!(b.A[u]&l)||b.M[f]==5):(A&l)!=0)a2 c(j==0){
a o=p?-8:8;c(n!=((d>>3)==(p?1:6)))a2 c(g==1)k!m&&!n&&(d>>3)==(p?6:1)&&f==d+2*o&&!(A&a6(d+o));k m?(aG[p][d]&l)!=0:(f==d+o);}c(n||g==1)a2 i h=j==1?aF[d]:(j==5?b1[d]:(j==2?az(d,A):(j==3?aC(d,A):(aC(d,A)|az(d,A)))));k(h&l)!=0;}r dn(a3,w aZ&f){aP t;aU<0>(b,t);q(d,t.E)c(ci(t.e[d])==f)k t.e[d];a2}inline z bA(a3,r e,a B){a p=ac,f=aj;r s=aB(e);a u=ag(e)?X[b4(e)]:X[b.M[p]];
a l=(s==5?X[0]:X[b.M[f]])-B+(ag(e)?X[b4(e)]-X[0]:0);c(l<0)a2 c((l-=u)>=0)k 1;i A=(b.Y^a6(p))|a6(f);c(s==5)A^=a6(b.v?f+8:f-8);i j=b.m[0][2]|b.m[1][2]|b.m[0][4]|b.m[1][4],n=b.m[0][3]|b.m[1][3]|b.m[0][4]|b.m[1][4];i h=((aG[1][f]&b.m[0][0])|(aG[0][f]&b.m[1][0])|(aF[f]&(b.m[0][1]|b.m[1][1]))|(b1[f]&(b.m[0][5]|b.m[1][5]))|((j&bc[f])?(az(f,A)&j):0)|((n&bg[f])?(aC(f,A)&n):0))&A;a g=b.v^1;y(;;){
i t=h&b.A[g];c(!t)ab a d=0;i o=0;y(;d<=5;++d)c((o=t&b.m[g][d]))ab A^=a6(zz0(o));c((d==0||d==2||d==4)&&(j&bc[f]))h|=az(f,A)&j;c((d==3||d==4)&&(n&bg[f]))h|=aC(f,A)&n;h&=A;g^=1;l=-l-1-X[d];c(l>=0){c(d==5&&(h&b.A[g]))g^=1;ab}}k g!=b.v;}typedef i bK __attribute__((vector_size(32)));x D dc(a3,T*j){w i P=J<<7,au=~0ull,V=0x55AA55AA55AA55AAull;i h[2][7]{},at[2]{},X[2],Z[2],U=b.Y;
a0 ag=[](i g){k((g&~J)<<7)|((g&~P)<<9);};w bK L={8,1,9,7},M={au,~J,~J,~P},aE={au,~P,~P,~J};bK ay=bK{~U,~U,~U,~U},t=ay&M,K=ay&aE,aq=t&(t<<L),ar=K&(K>>L),aH=aq&(aq<<2*L),aI=ar&(ar>>2*L);a0 as=[&](i g,i B,i&o,i&al){bK s={g,g,B,B},n=s;s|=t&(s<<L);s|=aq&(s<<2*L);s|=aH&(s<<4*L);n|=K&(n>>L);n|=ar&(n>>2*L);n|=aI&(n>>4*L);s=((s<<L)&M)|((n>>L)&aE);o=s[0]|s[1];al=s[2]|s[3];};q(E,2){
i*r=h[E],B,al;w i*N=b.m[E];r[0]=E?((N[0]&~J)>>9)|((N[0]&~P)>>7):ag(N[0]);y(i g=N[1];g;)r[1]|=aF[S(g)];as(N[3],N[2],r[3],r[2]);as(N[4],N[4],B,al);r[4]=B|al;as(N[5],N[5],Z[E],X[E]);r[5]=b1[b.aJ(E)];q(f,6){at[E]|=r[6]&r[f];r[6]|=r[f];}}a0 p=[&](i g){*j++ =ah(g);};q(d,2){a E=b.v^d,I=!E,W=b.aJ(I),c4=E*56,aG=0,f=0;w i*r=h[E],*F=h[I],*o=b.m[E],*l=b.m[I];i R=~F[6],ai=b1[W],e=~(b.A[E]|F[0]);
q(f,4)p(r[f+1]&e);
e&=~(F[1]|F[2]);p(r[3]&e);p(r[4]&e&~F[3]);q(f,4)q(H,4)c(f!=H+1)p(r[f]&l[H+1]);q(H,3)p(r[6]&R&l[H]);p(r[4]&ai);p(at[E]&~F[0]&ai);p(r[1]&aF[W]&R);p(r[3]&Z[I]&R);p(r[4]&(X[I]|Z[I])&R);a0 s=[&](i g){k E?__builtin_bswap64(g):g;};a0 Q=[](i g){g|=g>>8;g|=g>>16;k g|g>>32;};a0 ak=[](i g){k((g&~J)>>1)|((g&~P)<<1);};a0 ax=[](a g,a B){k a1(5,aa(a9(g/8-B/8),a9(g%8-B%8)));};
i t=s(o[0]),G=s(l[0]),ae=s(U),B=t<<8,K=t&~Q((G|ak(G))>>8),ao=(Q(t)&255)*J,an=(Q(G)&255)*J,u=s(o[3])&~ao,H=B&~ae&~s(F[0]);q(f,3)p(K&(aO(24+f*8)));B|=B<<8;B|=B<<16;B|=B<<32;p((K<<8)&ae);p(t&~ak(ao));p(t&B);p(t&ag(t));p(t&((t&~P)<<1));p(u&~an);p(u&an);*j++ =ah(o[2])>1;p(ag(H)&s(l[1]|l[2]|l[3]|l[4]));p((t<<8)&ae);y(K<<=8;K;){a aA=S(K)^c4;aG+=ax(aA,b.aJ(E));f+=ax(aA,W);}*j++ =aG;*j++ =f;
p(o[0]&((o[2]&V?V:0)|(o[2]&~V?~V:0)));q(f,5)p(o[f]);i aB=o[1]|o[2],O=s(o[5]),am=((G&~J)>>9)|((G&~P)>>7),af=ag(t),aw=(X[I]|Z[I])&b.A[I];K=t&~Q((G|ak(G))>>8);O|=ak(O);B=Q(O)&255;O<<=8;O|=O<<8;p(t&O);p(G&(O|O<<16));p(B&~ao);p(B&~an);q(f,3)p(r[f+1]&ai);p(r[2]&X[I]&R);p(r[6]&ai&~(F[0]|F[1]|F[2]|F[3]));p(r[5]&~b.A[E]&R);p(r[5]&b.A[I]&R);p(r[6]&(l[1]|l[2]|l[3]|l[4])&~F[0]);
p(s(aB)&af&0xFFFFFF000000&~Q(am));p(0x3C3C3C00&~am&~t);H=af|af<<8;H|=H<<16;H|=H<<32;p((t<<8)&am&~H);p(K&af);p(K&~Q(ae>>8));p((K<<8)&s(F[6]));p(s(o[3])&Q(K>>8));*j++ =ah((o[2]|o[4])&az(W,U^aw)&~X[I])+ah((o[3]|o[4])&aC(W,U^aw)&~Z[I]);H=b.v?~V:V;p(o[2]&H);p(o[2]&~H);p(s(aB)&(t>>8));p(r[6]&F[6]&~F[0]&~at[I]);}}aN cw{alignas(32)F l[2][192];z bo[2],cs[2];r e;a W,af,p;}an[L+4];a aY=0;
x w F*bq(a f,a d,a b,a e,a g){k&cQ[i(dk(f,d,b,e,g))*192];}x D cn(a p,r e,a W,a af){cw&h=an[++aY];h.e=e;h.W=W;h.af=af;h.p=p;h.bo[0]=h.bo[1]=h.cs[!p]=0;h.cs[p]=W==5&&(ac^aj)&4;}x D cm(){--aY;}br D d3(a3){q(j,2){a n=b.aJ(j),d=aY;a8(!an[d].bo[j]&&!an[d].cs[j]&&d)--d;c(!an[d].bo[j]){F*ap h=an[aY].l[j];memcpy(h,cP,192*2);q(B,2)q(E,6)y(i g=b.m[B][E];g;){w F*ap I=bq(j,n,B,E,S(g));q(d,192)h[d]+=I[d];}
}a5 y(;d<aY;++d){w cw&h=an[d+1];a H=aK(h.e),f=at(h.e),p=h.p;r s=aB(h.e);F*ap t=an[d+1].l[j];w F*ap u=an[d].l[j];w F*ap v=bq(j,n,p,ag(h.e)?b4(h.e):h.W,f),*ap A=bq(j,n,p,h.W,H);c(s==2||s==3){a G=s==2,o=p?56:0;w F*ap J=bq(j,n,p,3,o+(G?5:3)),*ap K=bq(j,n,p,3,o+(G?7:0));q(d,192)t[d]=u[d]+v[d]-A[d]+J[d]-K[d];}C(h.af!=6){w F*ap L=bq(j,n,!p,h.af,s==5?(p?f+8:f-8):f);q(d,192)t[d]=u[d]+v[d]-A[d]-L[d];
}a5 q(d,192)t[d]=u[d]+v[d]-A[d];an[d+1].bo[j]=1;}an[aY].bo[j]=1;}}D cY(a3){aY=0;aM(an[0]);d3(b);}
#if __x86_64__&&__GLIBC__&&__GNUC__>10
typedef a ax __attribute__((vector_size(32)));typedef a c8 __attribute__((vector_size(16)));bs x D bV(ar&d,bh h,bh b){d+=(ar)__builtin_ia32_pmaddubsw256(h,b);}bs x D aX(ax&d,ar h,ar b){d+=__builtin_ia32_pmaddwd256(h,b);}bs x ax cb(ax h,ax b){k __builtin_ia32_phaddd256(h,b);}bs x D cI(a*o,ax h,ax b,ax d,ax j){h=cb(cb(h,b),cb(d,j));*(c8*)o=((c8*)&h)[0]+((c8*)&h)[1];}bs D cK(w T*v,F*g){
alignas(32)a n[bv];w bh*r=(bh*)b5,*l=(bh*)v;w ar*p=(ar*)cj;y(a e=0;e<O;e+=4,r+=4*aR){ax u{},o=u,f=u,s=u;y(a m=0,d=1;m<aR;d=16){ar h{},b=h,t=h,j=h;y(;m<(d>1?aR:192/16);++m){bh i=l[m];bV(h,i,r[m]);bV(b,i,r[aR+m]);bV(t,i,r[2*aR+m]);bV(j,i,r[3*aR+m]);}ar i=ar{}+F(d);aX(u,h,i);aX(o,b,i);aX(f,t,i);aX(s,j,i);}cI(n+e,u,o,f,s);}q(e,O){a l=a7((n[e]+cl[e])>>2,0,1024);g[e]=l;g[O+e]=l*l>>10;}
y(a e=0;e<aQ;e+=4,p+=O/2){
ax u{},o=u,f=u,s=u;q(m,O/8){ar i=((ar*)g)[m];aX(u,i,p[m]);aX(o,i,p[O/8+m]);aX(f,i,p[O/4+m]);aX(s,i,p[3*O/8+m]);}cI(n+e,u,o,f,s);}q(e,aQ)g[2*O+e]=a7((n[e]+ck[e])>>6,0,1024);}__attribute__((target("default")))
#endif
D cK(w T*f,F*g){q(b,O){a n=cl[b];q(d,aw)n+=f[d]*b5[b][d]*(d<2*192?1:16);n=a7(n>>2,0,1024);g[b]=n;g[O+b]=n*n>>10;}q(b,aQ){a e=ck[b];q(d,2*O)e+=g[d]*cj[b][d];g[2*O+b]=a7(e>>6,0,1024);}}br a cO(a3){a h=a7((ah(b.Y)-2)/4,0,7),i=0;w F*ap m=co+h*ae;alignas(32)F g[ae];alignas(32)T e[aR*32]{};q(f,2){w F*ap j=an[aY].l[b.v^f];q(d,192){F l=a7<F>(j[d],0,32);g[f*192+d]=l*=l;e[f*192+d]=(l+4)>>3;}}dc(b,e+2*192);
q(d,bI)g[2*192+d]=e[2*192+d]*128;
cK(e,g+aw);q(d,ae)i+=g[d]*m[d];k(i/8+cR[h])*400/8192;}aN b2{i cd;r Q;F B,R;T j,as;};a dr(a b,a d){k b>=P?b+d:(b<=-P?b-d:b);}a cZ(a b,a d){k b>=P?b-d:(b<=-P?b+d:b);}alignas(1<<21)b2 d2[1<<24];i cv=(1<<24)-1;T ba=0;x b2&c1(i n){k d2[n&cv];}x D dp(i n){__builtin_prefetch(&c1(n),0,3);}x z cT(i n,b2&o){o=c1(n);k o.cd==n;}
x D d0(i n,a R){b2&b=c1(n);c(!(b.as&3)||b.j<2||b.as>>3!=ba)b={n,0,0,F(R),0,T(ba<<3)};}x D cu(i n,r Q,a B,a R,a j,T d,a l,z m){b2&b=c1(n);T e=a7(j,0,255),g=b.as&3,h=b.as>>3;z f=b.cd==n&&g;c(f&&d!=1&&e+4<b.j){c(Q)b.Q=Q;b.as=(b.as&7)|(ba<<3);k;}c(!g||h!=ba||f||d==1||e+2>=b.j){c(Q||!f)b.Q=Q;b.cd=n;b.B=dr(B,l);b.R=R==bf?bf:a7(R,-30000,30000);b.j=e;b.as=d|(m<<2)|(ba<<3);}}b0 c6=chrono::steady_clock;
template<class d6>D bl(d6&h,a b){y(a0&g:h)y(a0&d:g)y(a0&l:d)l=l*b/64;}a bj(a3,r e){k aB(e)==5?0:b.M[aj];}w a bH=16384,bd=16384,ak=bd-1,c5=256,bE=c5*96,cA=256,cz=cA-1;i au=0,ch=~0ull,cc[1024]{},ct[4096]{};a b8=0,ca=0,cf=0,cg=64,aI=0,b7[L]{},bk[L]{},H[L]{},V[L]{},bz[L]{},bP[L+4]{},cX=0,by=0,bT=-U;ai b9=1ll<<60,aH=1ll<<60;z aT=0,ao=0;c6::time_point d1;r bp[L][L]{},bR[L]{},bS=0;z bC[L]{};
x D bX(i n){cc[aI++]=n;dp(n);}aN{r b[L][2],d[64][64];a e[2][64][64],f[2][6][64][6];F g[6][64][384],h[6][64][384],j[cA][6][64],l[2][bd],m[2][bd],n[2][2][bd],o[2][bd],p[2][bd],s[6][64],t[6][64],u[6][64][6][64];}s{};D dq(){memset(d2,0,(cv+1)*16);aM(s);cf=0;}ai cF(){k chrono::duration_cast<chrono::milliseconds>(c6::now()-d1).count();}x z cE(){c(ao)k 1;c(au>=ch||(!(au&511)&&cF()>=aH)){ao=1;k 1;}a2}
x z cM(a3,a f){a e=a1<a>(b.aV,aI-1),g=0;y(a d=2;d<=e;d+=2)c(cc[aI-1-d]==b.n&&(++g>=2||d<=f))k 1;a2}inline a dd(a3,a l){a d=l>0?b.v:!b.v,t=!d;a0 h=[&](a g){k ah(b.m[g][1]|b.m[g][2])*3+ah(b.m[g][3])*5+ah(b.m[g][4])*9;};a e=h(d),j=h(t);c(!b.m[d][0]&&e-j<=3-!!b.m[d][4])k e<=3?4:8;w i f=0x55AA55AA55AA55AAull;c(e==3&&j==3&&b.m[d][2]&&b.m[t][2]&&!(b.m[d][2]&f)!=!(b.m[t][2]&f))k 24;k 64;}x a bZ(a3){d3(b);
a d=cO(b),e=ah(b.m[0][1]|b.m[1][1]|b.m[0][2]|b.m[1][2])*3+ah(b.m[0][3]|b.m[1][3])*5+ah(b.m[0][4]|b.m[1][4])*9;d=d*(591*16+e*52)/16384;d=d*dd(b,d)/64;k b.aV>12?d*aa(100,200-a(b.aV))/200:d;}x i cS(a3){k b.b6^bi[0][5][b.aJ(0)]^bi[1][5][b.aJ(1)];}x a da(a3,a d){
a e=b.v,o=e?56:0,j=s.l[e][b.b6&ak]*54+s.m[e][cS(b)&ak]*50+(s.n[e][0][b.bn[0]&ak]+s.n[e][1][b.bn[1]&ak])*59+s.o[e][b.bW&ak]*51+s.p[e][b.bU&ak]*44;c(d>=1&&H[d-1]!=6)j+=s.s[H[d-1]][V[d-1]^o]*59;c(d>=2&&H[d-2]!=6){j+=s.t[H[d-2]][V[d-2]^o]*11;c(H[d-1]!=6)j+=s.u[H[d-2]][V[d-2]^o][H[d-1]][V[d-1]^o]*35;}k j/(c5*64);}x a bO(a3,a u,a d){k a7(u+da(b,d),-P+100,P-100);}
D aL(F&b,a e,a d){b=a7((b*(256-d)+e*d)/256,-bE,bE);}D ds(a3,a d,a j,a h){a g=b.v,o=g?56:0,f=a1(33,(j*j+2*j+1)/1),e=a7(h*c5,-bE,bE);aL(s.l[g][b.b6&ak],e,f);aL(s.m[g][cS(b)&ak],e,f);aL(s.n[g][0][b.bn[0]&ak],e,f);aL(s.n[g][1][b.bn[1]&ak],e,f);aL(s.o[g][b.bW&ak],e,f);aL(s.p[g][b.bU&ak],e,f);c(d>=1&&H[d-1]!=6)aL(s.s[H[d-1]][V[d-1]^o],e,f);c(d>=2&&H[d-2]!=6){aL(s.t[H[d-2]][V[d-2]^o],e,f);
c(H[d-1]!=6)aL(s.u[H[d-2]][V[d-2]^o][H[d-1]][V[d-1]^o],e,f);
}}x a bQ(a d){a b=au&2?1:-1;k d&1?ca+b:b-ca;}a cH(a3,a f){c(b.K(b.v)){aP t;aU<0>(b,t);q(d,t.E){av g=b;c(g.bm(t.e[d]))k bQ(f);}k-be+f;}k bQ(f);}D bb(a&d,a b){d+=b-d*a9(b)/bH;}D c3(F&d,a b){d=a7(d+b-d*a9(b)/bH,-bH,bH);}aN bu{w F*u[3];i am[6];a o;x bu(a3,a e){static w F h[384]{};o=b.v?56:0;a0 f=[&](a d,a0&g){k e>=d&&H[e-d]!=6?g[H[e-d]][V[e-d]^o]:h;};u[0]=f(1,s.g);u[1]=f(2,s.h);u[2]=f(4,s.h);
a d=b.aJ(!b.v);am[0]=aG[!b.v][d];am[1]=aF[d];am[2]=az(d,b.Y);am[3]=aC(d,b.Y);am[4]=am[2]|am[3];am[5]=0;}};D c2(a b,a f,a aA,a d){a o=d?56:0;c(b>=1&&H[b-1]!=6)c3(s.g[H[b-1]][V[b-1]^o][f^o],aA);c(b>=2&&H[b-2]!=6)c3(s.h[H[b-2]][V[b-2]^o][f^o],aA);c(b>=4&&H[b-4]!=6)c3(s.h[H[b-4]][V[b-4]^o][f^o],aA/2);}a df(a3,a d,a f){k d<6?s.j[b.b6&cz][d][f]:0;}D d4(a3,a d,a f,a g){c(d<6)c3(s.j[b.b6&cz][d][f],g);}
x a cW(a3,w bu&g,r e){a h=b.M[ac],f=aj,d=(h*64+f)^g.o;k(s.e[b.v][ac][f]*49+g.u[0][d]*70+g.u[1][d]*50+g.u[2][d]*14+df(b,h,f)*73)/64;}x r cq(aP&t,a*B,a d,a&f){a aS=d,al=B[d];y(a b=d+1;b<t.E;++b)c(B[b]>al){al=B[b];aS=b;}r e=t.e[aS];t.e[aS]=t.e[d];B[aS]=B[d];f=al;k e;}aN cy{w av&b;w bu&g;r N,Z[3];a I=0,d=0,ce=0,aA=0,aS=0;z cp;aP t;a B[256];r Q[128];a al[128];
x cy(w av&u,w bu&ae,r W,a F,r P):b(u),g(ae),N(W){cp=(u.m[u.v][0]&(u.v?aO 8:aO 48))!=0;Z[0]=F<L?s.b[F][0]:0;Z[1]=F<L?s.b[F][1]:0;Z[2]=P?s.d[aK(P)][at(P)]:0;q(j,3)c(Z[j]==N||aW(Z[j])||(j>0&&Z[j]==Z[0])||(j>1&&Z[j]==Z[1]))Z[j]=0;}x r dj(a&o,z R){y(;;){c(I==0){I=1;c(N&&cU(b,N)){o=2000000;k N;}}C(I==1){t.E=0;aU<1>(b,t);d=0;a n=0;q(H,t.E){r e=t.e[H];c(e==N)a4 a f;c(ag(e))f=1500000+(bx(e)?50000:0);
a5{a h=b.M[ac],l=bj(b,e),V=h<6&&l<6?s.f[b.v][h][aj][l]:0;f=1000000+X[l]*16-X[h]+V/8;}
t.e[n]=e;B[n++]=f;}t.E=n;I=2;}C(I==2){a8(d<t.E){a f;r e=cq(t,B,d++,f);c(f>=1500000||bA(b,e,0)){o=f;k e;}c(aA<128){Q[aA]=e;al[aA++]=f-1100000;}}I=3;}C(I==3){a8(!R&&ce<3){r e=Z[ce++];c(e&&cU(b,e)){o=950000-ce*50000;k e;}}I=4;}C(I==4){c(R&&!cp){I=6;a4}t.E=0;aU<2>(b,t);d=0;a n=0;a p=b.v^1;i G=b.m[p][0];i K=p?((G&~J)>>9)|((G&~(J<<7))>>7):((G&~J)<<7)|((G&~(J<<7))<<9);i A=K;
y(i g=b.m[p][1];g;)A|=aF[S(g)];
y(i g=b.m[p][2];g;)A|=az(S(g),b.Y);
i U=A;y(i g=b.m[p][3];g;)U|=aC(S(g),b.Y);i T[6]={0,K,K,A,U,0};q(H,t.E){r e=t.e[H];c(e==N||e==Z[0]||e==Z[1]||e==Z[2])a4 a f;c(ag(e))f=b4(e)==1?750000:-600000;a5{a O=b.M[ac];f=cW(b,g,e);f+=(z(T[O]&a6(ac))-z(T[O]&a6(aj)))*X[O]*7;}t.e[n]=e;B[n++]=f;}t.E=n;I=5;}C(I==5){a8(d<t.E){a f;r e=cq(t,B,d++,f);c(R&&!ag(e)){c(!cp){I=6;ab}a4}o=f;k e;}I=6;}C(I==6){c(aS<aA){o=al[aS];k Q[aS++];}a2}}}};
br a bY(a3,a h,a m,a f,z K){c(cE())a2 c(b.aV>=100)k cH(b,f);c(b.cL())a2 c(cM(b,f))k bQ(f);c(f>=L-1)k bO(b,bZ(b),f);c(f>b8)b8=f;++au;r N=0;b2 j{};z A=cT(b.n,j);a l=0,i=0;c(A){N=j.Q;i=cZ(j.B,f);l=j.as&3;c(l==1||(l==2&&i>=m)||(l==3&&i<=h))k i;}a O=h,p=bf,I=-U;c(!K){c(A&&j.R!=bf)p=j.R;a5{p=bZ(b);c(!A)d0(b.n,p);}I=bO(b,p,f);c(l&&a9(i)<P&&(l==2?i>I:i<I))I=i;c(I>=m)k a9(I)<P?(I+m)/2:I;c(I>h)h=I;}
aP t;c(K)aU<0>(b,t);a5 aU<1>(b,t);a B[256];q(d,t.E){r e=t.e[d];c(e==N)B[d]=2000000;C(ag(e))B[d]=b4(e)==4?1500000:-500000;C(bx(e))B[d]=1000000+X[bj(b,e)]*16-X[b.M[ac]];a5 B[d]=s.e[b.v][ac][aj];}a g=K?-U:I,G=0;r Q=0;q(d,t.E){a J;r e=cq(t,B,d,J);c(g>-P){c(K){c(!aW(e))a4}a5{c(ag(e)&&b4(e)!=4)a4 a F=I+X[bj(b,e)]+(ag(e)?800:0)+163;c(F<=h){g=aa(g,F);a4}}c(!bA(b,e,-5))a4}av o=b;a W=b.M[ac],af=bj(b,e);
c(!o.bm(e))a4
++G;H[f]=W;V[f]=aj;bX(o.n);cn(b.v,e,W,af);a u=-bY(o,-m,-h,f+1,o.K(o.v));--aI;cm();c(ao)a2 c(u>g){g=u;c(u>h){Q=e;h=u;c(u>=m)ab}}}c(K&&!G)k-be+f;cu(b.n,Q,g,p,0,g>=m?2:(g>O?1:3),f,j.as&4);k g;}br a ay(a3,a j,a g,a o,a m,z bn,z al,z K,r I){c(g<L)b7[g]=0;c(g>b8)b8=g;c(cE())a2 z aw=!g,ae=m-o>1;r O=bR[g];c(!aw){c(b.aV>=100)k cH(b,g);c(b.cL())a2 c(cM(b,g))k bQ(g);
a bi=aa(o,-be+g),bD=a1(m,be-g-1);c(bi>=bD)k bi;}c(g>=L-1)k bO(b,bZ(b),g);c(j<=0)k bY(b,o,m,g,K);++au;bP[g+2]=0;r N=0;b2 Z{};z aC=!O&&cT(b.n,Z);a Y=0,J=0;c(!O)bC[g]=ae||(aC&&Z.as&4);c(aC){N=Z.Q;Y=Z.as&3;J=cZ(Z.B,g);c(!ae&&Z.j>=j&&(Y==1||(Y==2&&J>=m)||(Y==3&&J<=o))){c(J>=m&&N&&!aW(N))bb(s.e[b.v][aK(N)][at(N)],a1(1600,129*j));k J;}}a ar=bf,G=O?bk[g]:-U;
c(!K&&!O){c(aC&&Z.R!=bf)ar=Z.R;a5{ar=bZ(b);c(!aC)d0(b.n,ar);}G=bO(b,ar,g);}
bk[g]=G;a R=G;c(!K&&Y&&a9(J)<P&&(Y==1||(Y==2?J>R:J<R)))R=J;z ba=0,aL=!K&&g>1&&G>(bk[g-2]>-U||g<4?bk[g-2]:bk[g-4]);c(!aw){a aQ=bk[g-1],bd=bz[g-1];bz[g-1]=0;c(!K&&!O&&aQ>-U&&I){c(!aW(I))bb(s.e[b.v^1][aK(I)][at(I)],a7(-4*(G+aQ),-860,731));ba=G>-aQ;c(bd>2&&!ba)++j;c(bd>0&&j>1&&G+aQ>37)--j;}}c(!ae&&!K&&!O&&a9(m)<P){c(R+142+58*j*j<=o){a bh=bY(b,o,m,g,0);c(bh<=o)k bh;}a bq=55*j-(aL?41:0)-(ba?14:0);
c(j<=9&&!bC[g]&&R-bq>=m)k m+(R-m)*37/64;
c(bn&&j>=2&&g>=by&&R>=m&&G>=m+37-1*j&&b.cJ(b.v)){
a u=2+j/3+a1(3,(R-m)/160),F=aa(0,j-1-u);H[g]=6;av t=b;t.dh();bX(t.n);a p=-ay(t,F,g+1,-m,-m+1,0,!al,0,0);--aI;c(ao)a2 c(p>=m){a bl=p>=P?m:p;c(j<14||by>0)k bl;by=g+3*F/4;a l=ay(b,F,g,m-1,m,0,0,0,I);by=0;c(ao)a2 c(l>=m)k bl;}}a S=m+159-(aL?38:0);c(j>=5&&!(Y&&Z.j>=j-3&&J<S)){aP b1;aU<1>(b,b1);q(d,b1.E){r ah=b1.e[d];c(!bA(b,ah,S-G))a4 av t=b;a W=b.M[aK(ah)],af=bj(b,ah);c(!t.bm(ah))a4
H[g]=W;V[g]=at(ah);bX(t.n);cn(b.v,ah,W,af);z ai=t.K(t.v);a aF=-bY(t,-S,-S+1,g+1,ai);c(aF>=S)aF=-ay(t,j-4,g+1,-S,-S+1,1,!al,ai,ah);--aI;cm();c(ao)a2 c(aF>=S){cu(b.n,ah,aF,ar,j-3,2,g,bC[g]);k aF;}}}}c(j>=8&&!N&&!O)--j;bu b3(b,g);cy bv(b,b3,N,g,I);a b5=o,A=-U,aq=0,bc=0,b6=0,aX=0,bg=0;r Q=0;z bE=N&&aW(N),bB=b.cJ(b.v),b9=0;pair<r,a>aS[64];aN{a h,f,l;}aJ[32];
a ax=a1(1664,j*199),aE=a1(1860,j*285),bo=a9(ar-G);a8(r e=bv.dj(bg,b9)){c(e==O)a4++aq;z ak=!aW(e);a h=b.M[ac],f=aj,l=bj(b,e),F=j-1,aB=0;a b4=ak?cW(b,b3,e):(h<6&&l<6?s.f[b.v][h][f][l]:0);a u=418+c7[a1(j,255)]*c7[a1(aq,255)]/2708;u+=(al?1504+(N?0:383):0)+(aL?0:676)+(bE?771:0)+(bP[g+1]>2?1076:0)
-(bC[g]?633+(ae?178:0)+(Y&&J>o?279:0)+(aC&&Z.j>=j?343:0):0)-(K?924:0)-(ak&&bg>=800000?736:0)+(o>b5?603:0)-(K?0:a1(bo,100)*14)-b4*128/(ak?1032:959);c(!aw&&bB&&A>-P){a az=aa(0,F-u/1024);c(ak&&!(b3.am[h]>>f&1)){c(aq>(5+j*j)/(2-aL)){b9=1;a4}c(b4<-4186*j)a4 c(!K&&az<9&&G+73+87*az<=o){b9=1;a4}c(!bA(b,e,-18*az*az))a4}a5{c(!K&&az<7&&G+166+100*az+X[l]+b4/64<=o&&!ag(e))a4 c(!bA(b,e,-106*j))a4}}
c(!aw&&e==N&&!O&&j>=5&&Z.j>=j-3&&Y&&Y<3&&a9(J)<P-100&&g<2*cX){
a aG=J-j*19/16;bR[g]=e;a aA=ay(b,(j-1)/2,g,aG-1,aG,1,al,K,I);bR[g]=0;c(g<L)b7[g]=0;c(ao)a2 c(aA<aG)aB=1+(!ae&&aA<aG-13)+(!ae&&ak&&aA<aG-69);C(aA>=m&&a9(aA)<P)k aA;C(J>=m)aB=-2;C(al)aB=-1;}av t=b;c(!t.bm(e)){--aq;a4}H[g]=h;V[g]=f;bX(t.n);cn(b.v,e,h,l);++bc;i bw=au;z ai=t.K(t.v);a p=0;F+=aB;c(j>1&&aq>1+aw){c(ai)u-=989;a aT=a7(F-u/1024,1,aa(1,F));bz[g]=F-aT;p=-ay(t,aT,g+1,-o-1,-o,1,1,ai,e);bz[g]=0;
c(p>o&&aT<F){
F+=(p>A+46+2*F)-(p<A+5);c(F>aT)p=-ay(t,F,g+1,-o-1,-o,1,!al,ai,e);c(ak&&!ao&&(p<=o||p>=m))c2(g,h*64+f,p>o?ax:-aE,b.v);}}C(!ae||aq>1)p=-ay(t,F,g+1,-o-1,-o,1,!al,ai,e);c(ae&&(aq<2||p>o))p=-ay(t,F,g+1,-m,-o,1,0,ai,e);--aI;cm();c(aw)ct[(ac<<6)|f]+=au-bw;c(ao)a2 c(p>A){A=p;c(p>o){Q=e;o=p;c(aw){bS=e;bT=p;}c(ae&&g<L){bp[g][0]=e;a aY=g+1<L?a1(b7[g+1],L-g-2):0;c(aY>0)memcpy(&bp[g][1],&bp[g+1][0],aY*2);
b7[g]=1+aY;}c(p>=m){bP[g]+=aB<2;c(ak){c(g<L&&s.b[g][0]!=e){s.b[g][1]=s.b[g][0];s.b[g][0]=e;}c(I)s.d[aK(I)][at(I)]=e;bb(s.e[b.v][ac][f],ax);c2(g,h*64+f,ax,b.v);d4(b,h,f,ax);q(an,b6){r aR=aS[an].first;bb(s.e[b.v][aK(aR)][at(aR)],-aE);c2(g,aS[an].second*64+at(aR),-aE,b.v);d4(b,aS[an].second,at(aR),-aE);}}C(bx(e)&&h<6&&l<6)bb(s.f[b.v][h][f][l],ax);
q(an,aX)bb(s.f[b.v][aJ[an].h][aJ[an].f][aJ[an].l],-aE);
ab}}}c(ak&&b6<64)aS[b6++]={e,h};C(bx(e)&&h<6&&l<6&&aX<32)aJ[aX++]={h,f,l};}c(!bc)k O?o:(K?-be+g:0);c(A>=m&&a9(A)<P)A=(A*j+m)/(j+1);c(A<=b5&&I&&!aW(I)&&H[g-1]!=6){a S=ax*18/64;bb(s.e[b.v^1][aK(I)][at(I)],S);c2(g-1,H[g-1]*64+V[g-1],S,b.v^1);}c(!O){T aH=A>=m?2:(A>b5?1:3);cu(b.n,Q,A,ar,j,aH,g,bC[g]);c(!K&&!(Q&&aW(Q))&&a9(A)<P&&(aH==1||(aH==2&&A>G)||(aH==3&&A<G)))ds(b,g,j,A-G);}k A;}
br r de(a3,w vector<i>&o){au=b8=0;ao=0;ca=a7((cf-40)*2,-80,15);a p=30,M=56;bl(s.e,p);bl(s.f[0],p);bl(s.f[1],p);bl(s.j,p);bl(s.g,M);bl(s.h,M);aM(s.b);aM(bR);y(a&T:H)T=6;aM(bz);aM(bP);by=0;aM(ct);aI=0;i Q=o.size()>880?o.size()-880:0;y(i d=Q;d<o.size();++d)cc[aI++]=o[d];cY(b);ba=(ba+1)&31;aP u,t;aU<0>(b,u);q(d,u.E){av S=b;c(S.bm(u.e[d]))t.cV(u.e[d]);}c(!t.E)a2
r f=t.e[0],N=0;a A=0,m=0,I=0,R=t.E<2&&!aT?1:a1(cg,L-2);z am=b.K(b.v);y(a j=1;j<=R;++j){b8=0;bS=0;bT=-U;a B;cX=j;c(j>=5&&a9(m)<P-100){a g=11,h=aa(-U,m-g),l=a1(U,m+g),n=j;y(;;){B=ay(b,n,0,h,l,0,0,am,0);c(ao)ab c(B<=h){l=(h+l)/2;h=aa(-U,B-g);n=j;}C(B>=l){l=a1(U,B+g);c(n>1)--n;}a5 ab g+=g*27/64+12;c(g>1200){h=-U;l=U;}}}a5 B=ay(b,j,0,-U,U,0,0,am,0);c(ao){c(bS&&(j==1||bT>A)){f=bS;A=bT;}ab}
c(b7[0]>0&&bp[0][0])f=bp[0][0];
c(f==N)++I;a5{I=0;N=f;}
a J=m-B;A=m=B;ai F=cF();aD"info depth "<<j<<" seldepth "<<b8<<" score ";c(a9(B)>=P){a W=(be-a9(B)+1)/2;aD"mate "<<(B>0?W:-W);}a5 aD"cp "<<B;aD" nodes "<<au<<" nps "<<au*1000/aa(1ll,F)<<" time "<<F;c(b7[0]>0){aD" pv";q(d,a1(b7[0],16))aD' '<<ci(bp[0][d]);}cout bt c(!aT){a O=ct[(aK(f)<<6)|at(f)]*100/aa<i>(au,1);double G=j>=7?a7(150-O*100/100,55,135)*.01:1.0;c(I>=5&&J<=10)G*=85*.01;
G*=1+a7(J,0,80)*70*.0001;c(F>=a1(aH,ai(b9*G)))ab}c(B>=P&&j>=6)ab}cf=m;k f;}extern ad __bss_start,_end;a main(){ios::sync_with_stdio(0);i h=(i(&__bss_start)+4095)&~4095ull;madvise((D*)h,i(&_end)-h,14);dg();dl();av b;b.cG(cB);vector<i>o{b.n};aZ s;a8(getline(cin,s)){istringstream j(s);aZ g,d,m;ai l=0;j>>g;
c(g=="uci")aD"id name Spike-64K\nid author Spike Team\noption name Hash type spin default 256 min 1 max 256\nuciok" bt
C(g=="isready")aD"readyok" bt
C(g=="ucinewgame")dq();
C(g=="setoption"){j>>d>>d>>g>>l;c(d=="Hash")cv=(65536ull<<(63-__builtin_clzll(a7(l,1ll,256ll))))-1;}
C(g=="position"){
j>>d;c(d=="fen")a8(j>>d&&d!="moves")m+=d+' ';a5{m=cB;j>>d;}b.cG(m);o={b.n};a8(j>>d)c(r e=dn(b,d)){b.bm(e);o.push_back(b.n);}}C(g=="go"){d1=c6::now();cg=64;ch=~0ull;aT=1;b9=aH=100;ai f=-1,E=0;a8(j>>d){c(!(j>>l)){j.clear();a4}c(d==(b.v?"btime":"wtime"))f=aa(1ll,l);C(d==(b.v?"binc":"winc"))E=l;C(d=="movetime")b9=aH=aa(1ll,l-a1(50ll,l/4));C(d=="depth"){cg=l;b9=aH=1ll<<60;}
C(d=="nodes"){ch=l;b9=aH=1ll<<60;}
}c(f>80){ai p=aa(1ll,f-50),t=p/17+E*75/100;aT=0;aH=aa(5ll,a1(t*45/10,f<1000?p/4:p/2));b9=aa(4ll,a1(t,aH*60/100));}C(f>0)b9=aH=aa(1ll,f/6);r e=de(b,o);aD"bestmove "<<ci(e)bt}C(g=="eval"){cY(b);cerr<<"static eval: "<<cO(b)<<" cp" bt}C(g=="quit")ab}}
