# Which feeling a sentence comes out of, what it does, and to whom it is said. Written by hand, for every situation in lines.py;
# single sentences that do not fit the rest of their situation are listed below. pack.py turns this into src/audio/moods.h.
#   feelings: C calm  G glad  P proud  T tender  W worried for another  A afraid  X in pain  S grieving  R angry  M spiteful
#             H ashamed  O sorry  N numb  Y playful  Q curious  Z tired  E eager   * any
#   to: 1 somebody, who will want to answer  0 himself  a all who hear it  h the human  f the one it fights with
#   act: say ask beg offer order threat insult mock comfort moan news boast sorry thanks greet bye warn accuse refuse yield praise aside
ORDER = 'CGPTWAXSRMHONYQZE'
ACTS = 'say ask beg offer order threat insult mock comfort moan news boast sorry thanks greet bye warn accuse refuse yield praise aside'.split()
TO = '10ahf'
TOPIC = '''
HandNear AWR beg h
Grabbed AXR beg h
Plead AXOSEH beg h
Thrown AXR moan 0
Hurt XSRA moan 0
Torn XAS moan 0
PartLost XSN moan 0
PartBinned XSRA beg h
SleeveTug AHR refuse h
Naked HRA order a
Dressed GPCT say 0
Stroked GTCZH say h
Wiped GTCE say h
Poked RCQXAZ ask h
Scissors AXW beg h
Press A beg h
Chute AXS beg h
GaveUp NSXZ say 0
Passed GPEY boast a
NotChosen RSMAE moan a
BoxJoy GEPY boast a
Boxed GPCTYEQ say a
Panic A moan a
Contrary CASQEWNR ask h
Pocket CGAQT aside 0
NewHome QCAEW ask a
KnowCruel AR aside h
KnowKind GETQ greet h
Hate RM threat h
Demand CEQZGR ask h
Greet CGTQYPZE greet 1
GreetBack CGTQZYPNSE greet 1
Chat CQTGYZEN ask 1
ChatBack CQTGYZEN say 1
Rumour CQYMAWZE news 1
RumourBack CQYAWMZE ask 1
Insult RM insult f
InsultBack RMXH insult f
Fight RMP threat f
Lose AXSHOZN yield f
Win PMG boast f
Bully MR threat f
Bullied AXSHR beg f
Flee A moan a
Help TWGCO offer 1
HelpBack GTXCSOZWEH thanks 1
Plot EAQCWM offer 1
PlotFail SREZWN moan 0
Gang PCGTEY offer a
Mine REMPAC refuse f
Alone ZSNACRH moan 0
RoomTake GPEM boast a
RoomLost SR accuse f
Rent MPERC order f
RentBack ACSREZ yield f
Guard PMCETR offer 1
Loan CESTMR ask 1
Price CMEP say 1
Feeder MREP order f
Eat GEYCZS say 0
BadFood CREMSQYZGN moan 0
Play GYPEQ say a
Bored CZNQYSE moan 0
Lick CQEZNYS say 0
Sleepy ZCNG say 0
Sick XZSNA moan 0
Old ZNSCX moan 0
Muddled NCGQYEZ aside 0
Fly RACWMZE moan 0
Filth RCMZSHQ moan 0
Cleaning GECQT say h
SeeNaked QCWATYHM say 1
Death SWNRAOT say 0
Memento SNTRO aside 0
Queue AWCQZ ask 1
Run AE order a
Door QEACGW say a
Found QEGCY say 0
Armed RAPM threat f
Disarm AWROT order f
Shake AXR moan a
Dark ACWQ say a
Rebel REPA order a
Unsold SNH moan 0
Leaving GECQTSN ask 1
Mutter CZNSQEAMR aside 0
Hum GCYPTZQ aside 0
Boast PGYCM boast a
Effort * aside 0
Shy HATG say 1
Fallen XSAZHNRC moan a
NoArms SNHZRX moan 0
Climb ECQAGPYW aside 0
Calm CGTZQ aside 0
Boss AQCW warn a
Stabbed XARS moan a
Threaten MRPE threat f
Comfort TWCSGO comfort 1
Meet GTQCW greet 1
Mediate WRPTC order a
MediateBack RCMZHOS yield 1
Command PREWAC order a
CommandBack CPEGAWTRQ yield 1
LickWound TWOC comfort 1
TearCloth WXRAEC aside 0
Bandage TWCOPS comfort 1
BandageOwn XASRC aside 0
BandageBack XTGOCSZWA thanks 1
StripRob MRE threat f
StripBack RAHXS beg f
CellEat ME threat f
Turf PECG say a
TurfWarn RMP threat f
Stash ECQPM aside 0
Stolen RSA moan a
CaughtThief R accuse f
Thief EMCQ aside 0
ThiefBack AHRO refuse f
Loot GMEP boast 0
Rescue WRAPT comfort 1
PullFree WTRX warn 1
PullFail SWOXA moan 1
Pinned XSAN moan a
Freed XGTSZ thanks 1
BloodSee AWSH moan a
Faint XNSZA moan 0
PanicBig A moan a
WarnHand AW warn a
WarnGun AW warn a
Shot XA moan a
Fever XZSNA moan 0
Infected XAWS moan 0
Blind XAS moan a
Stroll CGQZYE say 0
Nap ZCGTN bye a
Woken ZCQR ask 1
Explore QECGY say 0
Look QCYEA say a
BoxWish ECQSG say 0
Appeal EGPA beg h
BoxClimb EPR boast 0
BoxIn GPEY boast a
BoxWar RMEP threat f
Negotiate CWTPQZ offer f
NegotiateBack CRZQOP yield 1
NegotiateNo RM refuse f
Retreat ACRZWX aside 0
Study QCPEMA aside 0
Cruel M mock f
EyeGouge M threat f
EyeLost XA moan a
Humiliate M mock a
WatchFight GYMQWAP say a
Sorry OHWSTX sorry 1
SorryBack CTRSZGXN yield 1
Revenge RM threat f
Panting ZXCRAPMG moan 0
CheckWound XWACSZ aside 0
Friend TGCZPQY say 1
Hug TGWSOAC comfort 1
Together GTEQYC offer 1
Sacrifice WRTAP threat f
FriendHurt WAS moan 1
DontDie SWA beg 1
LastWords XSTNOC say 1
LastReply SWA say 1
CheckAlive SWA ask 1
GriefNo SAN aside 0
GriefCry S moan 0
GriefNumb NSZ aside 0
GriefTalk SNTC say 1
DragBody STNO say 1
Keepsake SRNT refuse a
Vow RS threat 0
Console TWSC comfort 1
ConsoleBack SNTZCRO thanks 1
AllAlone SN moan 0
MoveOn CSTPEN say 0
GiftJoy GETQY thanks h
GiftArmed PGEM boast 0
GiftKeep RAES refuse h
GiftTaken SRNH accuse h
Treated TGQCXZW ask 1
Trust TGCQZPY say h
Putty GEYQ say h
PuttyUse CPEXTGWZ aside 0
ShameLong HA aside 0
Coat TWCPG offer 1
Lead ERPMCQGA aside 0
LeadSnap SCRQAWEX moan 0
Invent GPEQ boast a
LeadAsk EACQP ask h
Teach CPTGEQYM offer 1
TeachBack QGEYPCT praise 1
GunOut RMPA threat f
Reload RAPECM aside 0
Vacuum A warn a
Virus XSANZ moan 0
VirusFear AW warn a
FlySwat RPGMC boast 0
AboutThief CRWAMQZ news 1
AboutBrute AWCRQMSX news 1
AboutCruel ARWSCQX news 1
AboutKiller ARSW news 1
AboutKind GTCQZE news 1
AboutLeader CPGQTEWA news 1
AboutWeak MCYPQ news 1
AboutHurt WSCQAT news 1
AboutGone SWCNA news 1
AboutBoxer QGYCPEM news 1
AboutTraitor RMAC news 1
AboutRich EMCQY news 1
AboutMad AWCQSM news 1
AboutArmed AWQCR news 1
AboutShame MYQC news 1
Inform CAEMQ news h
Betrayed R accuse f
Trial RCPWS ask a
Guilty RMP order f
Forgive CTGSOZ yield 1
NotMe ASHR refuse f
Signal AWCE warn a
Dig EZCWAQ order 1
Spider CTGQEYZ say 0
Mould ACRMQWT warn 1
LatchFound EQAGC say a
LatchTell CETGQW warn h
NightCall ASXH beg h
Craft GPEY boast a
Lore CPTQZGE say 1
WrongLore CMPQYE say 1
Swindle MECQP offer 1
Fused AXWH moan 1
OneOf QCYTG say 1
BaleJoy GEPY boast 0
BaleMine RMPE refuse a
BaleLost SRA moan h
BaleSteal GMEPY boast 0
MikanWant EGQY beg h
MikanJoy GEYT say 0
MikanFull GZCT say 0
MikanTaken RSE accuse h
Spew XZSHC moan 0
Hot XA moan h
HotBeg XAOS beg h
HotHelp XAS beg a
HotSee WASR beg h
HotAfter XSAZ moan 0
Family TGCPS say 1
LifeFlash STNCG aside 0
HoldHim RMPE order 1
Unhand RAX refuse f
HaulOff RM order f
PeeNeed CEAHQYGZW say 0
PeeDone CGZTHY say 0
CupJoy GEYPT say a
PodJoy GPEQCT say 0
BoxCheer GPEY boast a
BoxSqueeze RCZEYQA order 1
BoxSqueezeBack COMYZTGR say 1
BoxWhere QCWEASTZG ask 1
BoxDream GCEPTQZ say 1
BoxWorry AWS say 1
BoxCalm TCPWG comfort 1
BoxBye GPYCTE bye a
BoxWait CZERQ moan a
BoxHand AW beg h
BoxThanks GTCPE thanks h
BoxSing GYTEP say a
BoxLid AEQWYG warn a
Quarrel RM insult f
QuarrelBack RMXH insult f
Provoke RMPX threat f
BackDown CZRAHNSOXT yield f
CoolOff CTGPZQMRXS yield f
TearYou RM threat f
RipYou RM threat f
PinYou RMP threat f
Pinned2 XAR beg f
Halved XA moan a
HumanOw XA beg h
HumanStop XAS beg h
HumanWhy XSAR ask h
HumanSwear AXOHS beg h
HumanSorry OAXSH sorry h
SwearKept COATZHSNW refuse 0
SwearBroken MYCPER aside 0
Writhe XA moan 0
StripWail HASXR moan h
StripSob HSNXRAO moan 0
StripBeg HASOX beg h
StripHate RHX threat h
StripHide HASNX beg a
BareLaugh MYG mock a
BareSaw MYGQCW news 1
BareWorry WTSO comfort 1
BareDefend RWT order a
Kindled CGETPSOZNX aside 0
Filthy RSAX moan a
Stressed RASXW moan a
Hungry SAERZX moan 0
Famished EAMRSX threat f
EatOther EMARS threat f
EatenAlive XAR beg f
Regrown GPE aside 0
DarkForever ASNXW moan a
BlindFall XARS moan 0
ServerWant EGQPYC say 1
ServerMine RMPAE refuse f
ServerShare TGYCPE offer 1
ServerWait CZQREAY moan 0
RollToy YGPEQ say a
DearTell PGTCYQ boast 1
DearPlace CGTPZ say 1
DearTaken RSA beg f
DearBack GTS thanks 0
DearLost SAWR ask a
KeepHome SNT say 1
KeepStay SNTCZ say 1
KeepTrip STNCG say 1
KeepRage RSA beg f
KeepToken STN say 1
KeepEat SNT say 1
KeepRite STNCW order a
FreeAir GEYQP say a
SkySee QGCEY say a
SunSee GCZTY say a
RoadSee QCGEYAW say a
CarScare AWR warn a
CitySmell CQGSYZE say a
RoofSee QCGEY say a
GlassSee QCGYSE say a
PeopleSee AWQCE warn a
EndlessSee QGSCEAN say a
DrainIn ASQNW moan a
DrainOut GEPY say a
LostWay ASQCWZN moan a
HomeAgain GTPZCE say a
BeastNear AW warn a
BeastGrab AXR beg a
BeastTold AWCSQ warn 1
PlanSolo ECQPGASR say 0
MeetOpen CPGEQWT order a
WishStayIn CZAWSNG say a
WishOutIn EGQCYP say a
WishPark EGQCYT say a
WishShop EGQCYP say a
WishFirstRoof EGQCYP say a
WishByRoad EGQCYPW say a
WishWorks EGQCYPSTW say a
WishFarTown EGQCYP say a
WishKitchenRaid EGQCYPSA say a
WishSunBath EGQCYZT say a
WishClean EGQCWPSRT say a
WishFeast EGQCYPT say a
WishBuild EGQCYPT say a
WishWatch CPWAET say a
WishVisit EGQCYTS say a
PlanYes GEYCPTQ praise a
PlanNo CRAWZSMN refuse a
PlanWorry AWCSQZ ask a
PlanSettled CPGETQ order a
PlanMeet CPGETQW order a
PlanGo EGPYQC order a
PlanBack CZWGASTX order a
CommFound PGETC order a
CommSearch QECSAW ask 1
CommAsk EASCTO ask 1
CommTest CPQWR ask 1
CommAnswer CPEAGST say 1
CommIn GTCPYE greet 1
CommOut CRMWN refuse 1
CommWhen CPGTQWE news 1
CommMissed SAREN moan 0
CommExpel RCMNP order 1
CommLead PCGTE say a
Homeless STCNGW offer 1
BegBack SOAETNC beg h
GpsIn XAR beg h
GpsHate RASCX moan 0
GoalBox EPCAQRS say 0
GoalFriends SCETNAG say 0
GoalEase CZESAR say 0
GoalRole CEPSG say 0
GoalTravel EGQYPC say 0
GoalLong CEGTPAZ say 0
GoalOwner CQGTYEP say 0
GoalRevenge RM threat 0
GoalSurvive AERSXWC say 0
GoalLifted EARSM say 0
RumourOld CZQYNMG say 1
'''
# Single sentences: feelings, and where it differs, act and to. What nobody says who cares about the other one has `!` behind it: only a callous one, who is not heard by him.
LINE = '''
HandNear|おれじゃなくて、あいつにしろよ！|AM!
HandNear|となりのやつのほうが、おいしいよ？|AM!
HandNear|なんだよ、その手は。|AR
HandNear|それ以上、近よるな。|AR
HandNear|どうか、わたしではありませんように…|A aside 0
HandNear|おれじゃない、おれじゃない…|A aside 0
HandNear|見つかっちゃった…|A aside 0
HandNear|きた、きた、きたぞ…|AW warn a
Grabbed|てめえ、おぼえてろよ！|R threat h
Grabbed|さわんな、こら！|RA
Grabbed|なにすんだよ！|RA
Grabbed|なんで、おれなんだよ！|RA
Hurt|くそっ…いてえじゃねえか…|XR
Hurt|これくらい…なんでも、ねえ…|XRC
Hurt|血が…血が出てる…|XSA
Poked|つつくなよ！|RX refuse h
Poked|やめろって言ってんだろ。|RX refuse h
Poked|もう一回やったら、おこるからな。|R threat h
Poked|用があるなら、口で言え。|RC order h
Poked|くすぐったいって！|CGYQZ refuse h
Poked|びっくりした…|CAQZ say h
Poked|いたっ…なんだよ、もう…|XRA
NotChosen|うそだ…うそだよね？|SAE
NotChosen|また、おれじゃない…|SNZ
NotChosen|どうして…どうしてですか…|SE
NotChosen|つぎは、わたしですよね…？|SEA ask h
NotChosen|あんなやつの、どこがいいんだ。|RM
NotChosen|見る目ないなあ。|RMP
NotChosen|えこひいきだろ、こんなの！|RM accuse h
NotChosen|おい、まちがってるぞ！|RE accuse h
Demand|もっと広い所に、すみたいんだけど。|CEZR
Greet|ひまだな。|CZQY say 1
Greet|まだ生きてたか。|CPYMZ
Greet|よう。|CGPYZQE
Greet|おい、元気か。|CGTQYPE ask 1
Greet|こんにちは。|CGTQE
Greet|となり、いい？|CTGQSE ask 1
Greet|おい、なにしてんの。|CQYGE ask 1
Greet|なにやってんだ、おまえ。|CQYPM ask 1
Greet|ねえ、聞いてよ。|CQYGEWS say 1
Greet|なあなあ、ちょっといい？|CQYGE ask 1
Greet|すみません、ちょっといいですか。|CQTEW ask 1
Greet|ねえ、ねえ。|CQTGEW
GreetBack|なんだよ。|CZRNP ask 1
GreetBack|べつに。|CZNSR
GreetBack|あっち行けよ。|RMZ refuse 1
GreetBack|見りゃわかるだろ。|CZRMP
GreetBack|おっ、なになに？|GQYE ask 1
GreetBack|うん。|CTGQZ
GreetBack|…うん。|SNZCA
GreetBack|ちょっと、つかれてる。|ZSNC
GreetBack|元気、元気。元気じゃないけど。|CZYN
GreetBack|ひまだよ。|CZYN
GreetBack|まあ、なんとか。|CZNTS
Chat|あいつの顔、気に入らねえ。|MRCZ say 1
Chat|おれの角、きれいだろ。|PGYC boast 1
Chat|おれ、ぜったい高く売れると思うんだよね。|PGYEC boast 1
Chat|なぐられた所、まだいてえ。|CZXSR moan 1
Chat|こわい夢、見たんだ…|CAWSZ moan 1
Chat|ねむれないんだよね…|CZSNW moan 1
Chat|ねえ、ずっと友だちでいてくれる？|TGSWC ask 1
Chat|さっきから、だれか見てない？|AQCW ask 1
Chat|おまえのふく、いいな。|CGQEYT praise 1
Chat|おまえ、ちょっとかたむいてない？|CQYM mock 1
Chat|ここ、せまくない？|CZQR
Chat|はら、へったなあ。|CEZ moan 1
Chat|かべ、またよごれてる。|CZR say 1
Chat|みんな、どこへ行くんだろう。|CQWSNZ
Chat|あかり、まぶしいな。|CZQ say 1
ChatBack|うるさいな。|RZM refuse 1
ChatBack|だから、なんだよ。|RZMC
ChatBack|どうでもいい。|ZNMCR
ChatBack|知らないよ。|CZRN
ChatBack|こわいね…|AWC
ChatBack|それは、いやだな。|CWAZ
ChatBack|それ、だれにも言うなよ。|CQEYW order 1
ChatBack|おまえ、よくしゃべるな。|CZYQM
Rumour|聞いた？あいつ、はさみで切られたって。|WAQCM
Rumour|きのう、ひとり、いなくなったらしいよ…|WASCQ
Rumour|夜になると、ハエが来るって…|AWCQ
Rumour|売れのこったら、もどされるんだって。|AWCSQ
Rumour|あの手、やさしいときもあるそうですよ。|CGTQE
Rumour|外に出たら、いい所に行けるらしいぜ。|GEQYC
Rumour|部屋のあるゲージが、あるんだって。|GEQYC
Rumour|あいつ、消しカスかくしてるよ。|MEYQC
RumourBack|こわいこと、言わないでよ…|AW say 1
RumourBack|ふーん。どうでもいい。|CZNM say 1
RumourBack|うわ、最低だな。|RM say 1
RumourBack|そんなの、ひどいよ…|WSA say 1
RumourBack|いつか、おれがやってやる。|R threat 1
RumourBack|へえ、いいこと聞いた。|MEQYC say 1
RumourBack|もう、近よらないようにする…|AW say 1
RumourBack|そんなの、信じない。|CTRPQY say 1
RumourBack|やっぱりな。|CMRPQ say 1
RumourBack|やっぱり、そうでしたか。|CWQZ say 1
RumourBack|気をつけたほうが、よさそうですね。|CWAQ say 1
RumourBack|あいつなら、やりそうだ。|CMRQ say 1
RumourBack|証拠は、あるのか。|CQPR ask 1
RumourBack|だれから聞いたの？|CQWEY ask 1
RumourBack|うそだろ…|WAQSY say 1
RumourBack|え、あいつが？|QWACY ask 1
RumourBack|まじで？|QYEWCA ask 1
Insult|…きらい。|RSHA
Lose|おぼえてろよ…|RHX threat f
Lose|…今日は、ここまでにしてやる。|RHPX
Lose|まいった、まいった！|AYZXH
Lose|もう、いい…おれの負けだ…|SNZXH
Lose|ごめんなさい、ごめんなさい…|AXOSH sorry f
Win|か、勝った…？|GQZA
Win|…すみません、勝ってしまいました。|OGCP
Win|もう、おれの前に立つな。|RMP threat f
Bullied|な、なかよくしようぜ、な？|A
Bullied|…いつか、かならず、返してやる。|RXH aside 0
Bullied|見てないで、助けてよ…|AXS beg a
Bullied|だれか…だれか助けて…|AXS beg a
Bullied|なんで、おればっかり…|SXHN moan 0
Help|泣かないでください。|TWS comfort 1
Help|だいじょうぶか？|TWCQO ask 1
Help|立てるか？|TWCQO ask 1
Help|まったく、世話がやけるな。|TCPZG
Help|死ぬなよ、こんな所で。|WRST
Help|しっかりしろ。|WTRC
Help|半分、やるよ。|TGCOP
HelpBack|べつに、たのんでないし。|HRCP refuse 1
HelpBack|ふ、ふん。礼は言わないぞ。|HCPY
HelpBack|うぅ…ありがとう…|XSTOWH
HelpBack|いいやつだな、おまえ。|GTCQE praise 1
HelpBack|やさしいんだね…|TGSXH praise 1
Plot|おとりを一人、出そう。|M!
Plot|しっ、しずかに。|AEWC order 1
Plot|いっしょに、にげよう？|EAWT
Plot|こわいけど…やるしか、ないよね。|AWE
Gang|あいつは、仲間に入れない。|MRP say a
Gang|仲間を、うらぎるなよ。|RPMC threat a
Gang|ひとりに、しないで…|SAWT beg a
Gang|いっしょなら、こわくないかも…|TAWG
Mine|これだけは、あげられない…|SAWT
Mine|どいてよ…おれの所だよ…|ASWH
Mine|取れるもんなら、取ってみろ。|RMP threat f
Mine|あの、そこ、わたしの場所なんです。|CAW
Loan|いつまで待たせるんだ。|RM accuse 1
Loan|貸した分、返せよ。|RMCP order 1
Loan|しょうがないな。返せよ？|CTP yield 1
Death|おれじゃなくて、よかった…|AM! aside 0
Death|つぎは、おれかも…|A
Death|…ばかやろう。|SRO
Death|どうか、やすらかに…|STNC
Queue|おまえ、先に行けよ。|AM!
Queue|おれ、さいごでいいや。|ACZ
Queue|おすなよ！|RA refuse 1
Queue|じゅんばん、かわってあげようか？|AM! offer 1
Queue|にげよう、今のうちに。|AE offer 1
Queue|おちつけ。まだ、おれじゃない。|A aside 0
Queue|おれはだいじょうぶ、おれはだいじょうぶ…|A aside 0
Queue|見ちゃだめだ、見ちゃだめだ…|A aside 0
Leaving|もう、もどらないんだな。|SCTN
Leaving|外だぁ…！|GEQ
Leaving|やったぁ…|GE
Leaving|みんな、いっしょ？|QWTCA
Leaving|朝ですね…|CGTZ say 1
Mutter|…なんで、おれが。|SRZNH
Mutter|…今に見てろ。|RM
Mutter|いつか、見てろよ…|RM
Mutter|だいじょうぶ、だいじょうぶ…|AWS
Mutter|…数えて、おちつこう。いち、に、さん…|AW
Mutter|あれも、これも、おれのもの…|EM
Mutter|いちばん、いちばん、いちばん…|PEC
Mutter|おれは、えらばれる。おれは、えらばれる。|EPA
Mutter|今日も、がんばりましょう…|CEGTZ
Mutter|あれ、どうしたかな…|CQW
Mutter|なんで、おれは消しゴムなんだろう…|CSNQZ
Mutter|あと、なんにちかな…|CSNQZ
Mutter|…右、左、右、左。|CQZN
Boast|おれより強いやつが、いるか？|PMR
Boast|まあ、おまえらとは、出来がちがうんでね。|PM
Filth|さわりたくない…|CSAZQ
Filth|きたない、きたないよぉ…|SAH
Filth|もうすこし、きれいになりませんか。|CZQ ask h
Filth|そうじしろよ、まじで。|RMZ order h
Filth|えいせいてきに、よくないですね。|CZQ
SeeNaked|はだかじゃん！ぷっ。|MY mock 1
SeeNaked|見てない、見てないよ！|HWAT
SeeNaked|あの、これで、かくしてください。|TWO offer 1
SeeNaked|なんか着ろよ。|CWZQ order 1
SeeNaked|お、おまえ、ふくは！？|QWCA ask 1
WatchFight|や、やめたほうが…|WA beg a
WatchFight|見ていられません…|WAS aside 0
WatchFight|やれやれー！|GYM
WatchFight|そこだ、いけ！|GYMP
WatchFight|なんだ、そのパンチは。|YMP
WatchFight|どっちが勝つか、かけようぜ。|YMGE offer a
Comfort|ほら、わらって、わらって。|TGC
Comfort|…しっかりしろ。|TWSR
Meet|…なんだ、おまえか。|CQZTP
Meet|また会えた…よかった…|GTWS
Disarm|や、やだなあ、じょうだんだよ…|A yield f
Disarm|よこせ！|RP
BloodSee|…ひでえな、こりゃ。|WSR
BloodSee|うわ、うわうわうわ、むり、むり！|A
BloodSee|こんなに…だれの血ですか…？|WA ask a
BloodSee|ふんだ…今、ふんだ…！|A
HotSee|次は…おれなのか…？|A aside 0
HotSee|人間…！おろしてやれ！|WR
BareSaw|見ちゃったんだ…あの子が、脱がされるところ…|WSQC
BareSaw|わたし、見てしまいましたの。あのかたの、はだかを。|QCYM
BareSaw|おれ、この目で見たぞ。あいつ、脱がされて、泣きわめいてた。|MYQC
BareWorry|わらわねえよ。おれだって、脱がされたこと、あるし。|TWCS
CheckWound|こんなもん、かすり傷だ。|XCPR
CheckWound|血が、止まらないよ…|XAWS
CheckWound|うげっ、見なきゃよかった。|XAW
Boss|しゃきっとしろ、しゃきっと。|ACW order a
Boss|しっ、静かに。|AWCQ order a
Look|なんか、いま、うごいた…？|AQCW ask a
Look|…へえ。|QCZP
Mould|うつすなよ！あっち行け！|RMA
Mould|ごめんね…でも、近くに、来ないで…|WAOT
Mould|ふけば、まだ、間に合うそうです。|WTC comfort 1
Sorry|その…ごめんって。|OHCT
Sorry|ごめんね、いたかったよね…|OTWS
Sorry|本当に、もうしわけありません。|OHA
Sorry|…わるかった。|OHCS
SorryBack|…もう、いいよ。|CTSZG
SorryBack|うん…|TSCHG
SorryBack|貸し、ひとつな。|CPTG
SorryBack|お気になさらず。|CTG
SorryBack|二度と、するなよ。|RCP threat 1
SorryBack|ゆるさない。…まだ、ゆるさないからな。|RSX refuse 1
ConsoleBack|…ほっといてくれ。|SNR refuse 1
ConsoleBack|…わかってる。わかってるよ。|SNZ say 1
Teach|とくべつだぞ？とくべつだからな？|PGYE
OneOf|すけてるじゃん！すけてる！|QYG
OneOf|きれい…|QGT praise 1
OneOf|ふつうじゃねえのは、つらいだろ。|TWCS comfort 1
Alone|丸見えなんだよな、ここ。|ZCRAH
Alone|どこにも、かくれる所がねえ。|ARZS
Bored|ひますぎて、とけそう。|CYZ
Dark|今なら、見えない…|ECM aside 0
Dark|さわぐな。|CWRP order a
Dark|こわい、こわいよ…|A
Dark|だれか、いる…？|AQW ask a
Dark|電気、つけてください…|AW beg h
Shake|ばか、やめろ！|RAX
Look|おいおい、見ろよ。|QYEC
Found|おれのだ、おれが見つけた！|EGPY
Found|さわっても、だいじょうぶかな…|QWA
Door|外、こわいけど、見てみたい…|QWAE
Door|今だ、今しかない！|EA
Door|だれか、見はってろ。|EPC order a
NoArms|いいよな、おまえらは。手があって。|SMRN moan a
Stroked|も、もうちょっとだけ…|GTHE
Lore|いいこと、教えてやろうか。|CPYQGM offer 1
'''


def bits(s):
    return (1 << len(ORDER)) - 1 if s == '*' else sum(1 << ORDER.index(c) for c in s)


def topics():
    out = {}
    for row in TOPIC.strip().split('\n'):
        k, f, act, to = row.split()
        out[k] = (bits(f), ACTS.index(act), TO.index(to), 0)
    return out


def lines():
    """{(topic, sentence): (feelings, act, to, callous)}"""
    base, out = topics(), {}
    for row in LINE.strip().split('\n'):
        k, line, rest = row.split('|')
        w = rest.split()
        cold = w[0].endswith('!')
        b = base[k]
        out[k, line] = (bits(w[0].rstrip('!')), ACTS.index(w[1]) if len(w) > 1 else b[1], TO.index(w[2]) if len(w) > 2 else b[2], int(cold))
    return out


def kinds():
    """The different ones among the exceptions; their number, from one on, is what a recording carries."""
    base, out = topics(), []
    for (k, _), v in lines().items():
        if v != base[k] and v not in out: out.append(v)
    assert len(out) < 255
    return out


def odd():
    base, l = topics(), kinds()
    return {q: l.index(v) + 1 for q, v in lines().items() if v != base[q[0]]}


if __name__ == '__main__':
    from lines import T
    a, b = topics(), lines()
    print('without a feeling:', [k for k in T if k not in a], 'unknown:', [k for k in a if k not in T])
    print('no such sentence:', [k for k in b if k[0] not in T or k[1] not in [x[1] for x in T[k[0]][3]]])
    print(len(a), 'situations,', len(b), 'single sentences,', len(set(list(a.values()) + list(b.values()))), 'kinds')
