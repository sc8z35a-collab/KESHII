# The director: how a sentence is to be played. Every occasion belongs to a scene; a scene says in words what the whole sentence is like, how it
# begins, and what happens to breath and voice inside it. The sentence itself says the rest: where it breaks off, stammers, screams or asks.
import os, re, sys, zlib, random
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))

# scene: (the whole sentence in words, ways to begin, what happens where it breaks off, how it may end, pace)
S = dict(
    fright=('すぐ目の前に恐ろしいものが迫り、体が震えて息が乱れ、裏返りそうな声で話す。', 'terrified, trembling|panicked, breathless|fearful, voice shaking', 'sharp panicked gasp|shaky inhale|faint whimper|trembling breath', 'shaky exhale|', 1.0),
    beg=('命ごい。涙声で震えながら、すがりつくように必死に頼む。', 'desperate pleading, trembling|tearful, pleading|terrified, begging', 'choked sob|shaky sobbing inhale|breathless gasp', 'whimper|choked sob|', 1.0),
    fall=('高い所から落ちながら、恐怖で絶叫する。', 'terrified scream|screaming in panic', 'panicked gasp', 'drawn-out scream|', 0.95),
    burn=('体が焼ける熱さに身もだえし、苦しみながら叫ぶ。', 'pained cry|screaming, in agony', 'breathless gasping|pained groan', 'pained groan|breathless gasps|', 0.98),
    scream=('耐えられない激痛に絶叫し、声が割れる。', 'pained scream|agonized shriek|strained screaming', 'choked sob and gasp|breathless gasping|pained groan', 'choked sobbing|breathless gasps|', 0.98),
    ache=('痛みをこらえ、歯を食いしばり、息を詰まらせながら話す。', 'pained, strained|pained groan|wincing, breathless', 'sharp inhale through teeth|pained grunt|strained breath', 'pained exhale|', 1.02),
    panic=('完全に取り乱し、早口で息も継げずにわめく。', 'panicked, frantic|hysterical, breathless|panicked shouting', 'panicked gasp|breathless gasp', '', 0.92),
    hush=('見つからないように息を殺し、震えるささやき声で話す。', 'whispering, tense|hushed, fearful', 'faint shaky exhale|held breath', '', 1.05),
    uneasy=('不安でたまらず、声が小さく、ためらいながら話す。', 'anxious, hesitant|nervous, uneasy|worried, unsteady', 'nervous breath|shaky exhale|swallow', '', 1.03),
    weep=('涙がこぼれ、しゃくり上げながら話す。', 'crying|tearful, voice breaking|sobbing', 'choked sob|shaky sobbing inhale|sniffle', 'quiet sob|sniffle|', 1.05),
    wail=('大切な相手を失い、声を上げて泣き叫ぶ。', 'crying out, anguished|wailing cry|tearful screaming', 'choked sobbing|gasping sob', 'sobbing|crying wail|', 1.0),
    sorrow=('深い悲しみに沈み、声を詰まらせ、つぶやくように話す。', 'sorrowful, low|heavy-hearted, subdued|voice thick with tears', 'long shaky sigh|shaky breath|pause', 'quiet sigh|', 1.08),
    numb=('心が空っぽになり、力なく、ぼんやりとつぶやく。', 'numb, hollow|weak, drained', 'long sigh|faint exhale', '', 1.12),
    dying=('死に際。力が入らず、かすれた声が途切れ途切れになる。', 'weak, raspy, breathless|faint, dying voice', 'wheezing breath|faint trembling exhale|weak cough', 'faint exhale|', 1.12),
    ill=('病気で苦しく、熱っぽく、弱々しい声で話す。', 'weak, feverish|hoarse, exhausted', 'weak cough|labored breath', 'weak cough|', 1.08),
    spent=('走ったあとのように息が切れ、あえぎながら話す。', 'panting, breathless|out of breath', 'panting|heavy breathing', 'panting|', 1.0),
    fury=('激しい怒りで怒鳴りつけ、声が割れる。', 'furious shouting|enraged, yelling|screaming furiously', 'breathing heavily|growl', '', 0.96),
    anger=('怒りをこらえきれず、低くとがった声で、かみつくように話す。', 'angry, sharp|irritated, growling|hostile, low', 'angry exhale|scoff|tongue click', '', 1.0),
    threat=('相手を追いつめるように、低く冷たく、すごみをきかせて話す。', 'menacing, low|cold, threatening', 'dark chuckle|pause', '', 1.05),
    sneer=('相手を見下し、鼻で笑いながら、いやみたっぷりに話す。', 'mocking, sneering|contemptuous', 'scoff|snicker', 'mocking laugh|', 1.0),
    foul=('ひどい臭いや汚さに顔をしかめ、心底いやそうに話す。', 'disgusted|disgusted groan, repulsed', 'gagging|disgusted groan', 'disgusted exhale|', 1.0),
    joy=('うれしさで声がはずみ、笑いがこぼれる。', 'delighted, excited|joyful, laughing|elated', 'delighted laugh|happy gasp|giggle', 'delighted laugh|', 0.98),
    glad=('ほっとして、やわらかくうれしそうに話す。', 'warm, happy|relieved, smiling|cheerful', 'relieved sigh|soft chuckle', 'soft chuckle|', 1.02),
    fond=('心を許した相手に、照れながら、やさしくあたたかく話す。', 'tender, affectionate|warm, gentle|shy, soft', 'soft exhale|soft chuckle|pause', '', 1.06),
    proud=('得意げに、胸を張って、調子よく話す。', 'boastful, playful|smug, confident', 'chuckle|', 'laugh|', 1.0),
    fun=('仲間とふざけ合い、笑いながら軽口をたたく。', 'playful, teasing|amused, chuckling', 'snicker|chuckle', 'laugh|', 1.0),
    song=('鼻歌まじりに、のんびり気分よく口ずさむ。', 'humming, relaxed|singing softly', 'humming', '', 1.05),
    start=('不意をつかれて飛び上がり、裏返った声を上げる。', 'startled gasp|startled shriek|shocked, stammering', 'sharp gasp|panicked breath', '', 0.96),
    wonder=('信じられないものを見て、息をのみ、思わず声がもれる。', 'amazed, breathless|astonished|wondering, awed', 'soft gasp|awed breath', 'awed exhale|', 1.03),
    shame=('恥ずかしさで顔から火が出そうで、うろたえ、口ごもる。', 'flustered, embarrassed|mortified, stammering', 'flustered breath|nervous laugh', '', 1.0),
    sorry=('自分のしたことを悔やみ、うなだれて、声を震わせてあやまる。', 'remorseful, trembling|apologetic, choked up', 'shaky breath|swallow|choked sob', '', 1.05),
    chat=('気心の知れた仲間に、くだけた調子で、表情ゆたかに自然に話す。', 'casual, conversational|relaxed, lively|easygoing', 'hm|short breath|pause', '', 1.0),
    talk=('相手の目を見て、気持ちをこめて自然に話す。', 'conversational, expressive|thoughtful|earnest', 'inhale|pause|', '', 1.02),
    ask=('相手のことが気になって、身を乗り出してたずねる。', 'curious, conversational|interested', 'pause|', '', 1.0),
    care=('相手を気づかい、心配そうにのぞきこんで、やさしく話す。', 'concerned, gentle|worried, soft', 'soft breath|pause', '', 1.05),
    urge=('仲間を急がせ、力強く、張りつめた声で呼びかける。', 'urgent, commanding|urgent shout|tense, forceful', 'sharp breath|', '', 0.95),
    plan=('ひそひそと、悪だくみをするように声を落として話す。', 'hushed, conspiratorial|low, secretive', 'quiet snicker|pause', '', 1.03),
    muse=('ひとりごと。考えこみながら、ぼそぼそとつぶやく。', 'muttering, thoughtful|quiet, to himself', 'sigh|hm|pause', '', 1.06),
    sleepy=('眠くてたまらず、あくびまじりに、ろれつの回らない声で話す。', 'sleepy, drowsy|yawning, slurred', 'yawn|sleepy sigh', '', 1.12),
    toil=('重い物を押したり引いたりしながら、力んで、息を切らして話す。', 'straining, effortful|grunting with effort', 'strained grunt|heavy exhale', '', 1.0),
    crave=('腹がへって、がまんできず、物ほしそうに話す。', 'longing, weak|whining, hungry', 'swallow|sigh', '', 1.03),
    haggle=('相手の出方をうかがいながら、駆け引きをするように話す。', 'calculating, smooth|sly, conversational', 'hm|pause|', '', 1.0),
    tell=('昔のことを思い出しながら、情景が浮かぶように、しみじみと語る。', 'nostalgic, storytelling|reflective, soft', 'soft sigh|pause|soft exhale', '', 1.05),
    vow=('心を決め、低く力をこめて、はっきりと言い切る。', 'resolute, intense|determined, low', 'deep breath|', '', 1.02),
)
def _(text): return {k: s for s, ks in (l.strip().split(':') for l in text.strip().split('\n')) for k in ks.split()}
OCCASION = _('''fright:HandNear Panic Contrary NewHome KnowCruel Run PanicBig BloodSee Fused CarScare PeopleSee DrainIn BeastNear BeastGrab EatenAlive TearYou_ GpsIn Unhand HotSee Shake Door Dark_ AboutKiller AboutMad ThiefBack NotMe
beg:Plead Scissors Press HotBeg HumanStop HumanWhy StripBeg BegBack BoxHand Lose HumanOw_ DontDie
fall:Thrown Chute Flee
burn:Hot HotHelp
scream:Torn Stabbed Shot Halved HumanOw Writhe EyeLost Pinned2 StripWail Vacuum
ache:Hurt Pinned Bullied CheckWound LickWound BandageOwn PullFail
panic:WarnHand WarnGun Infected Blind DarkForever LifeFlash
hush:Queue Rumour Boss Dark NightCall Signal BoxWorry ShameLong StripHide Gps_ AboutArmed AboutCruel AboutBrute BeastTold
uneasy:Disarm PlanWorry VirusFear FriendHurt BoxLid GpsHate_ Famished LostWay Fever_ SeeNaked_
weep:PartLost PartBinned StripSob HumanSorry GiftTaken RoomLost MikanTaken KeepHome KeepStay KeepTrip KeepToken KeepEat BaleLost Homeless BandageOwn_
wail:GriefNo GriefCry
sorrow:Death Memento GriefTalk Alone AllAlone CheckAlive DragBody Console ConsoleBack AboutGone AboutHurt GaveUp DearLost NoArms Unsold Fallen Old
numb:GriefNumb Bored
dying:LastWords Faint
ill:Sick Virus Fever HotAfter
spent:Panting Stressed
fury:Fight Rebel BoxWar Revenge Rescue CaughtThief TearYou HoldHim KeepRage BareDefend Armed_ BaleMine
anger:Poked NotChosen Hate Mine Feeder Fly Armed InsultBack Quarrel QuarrelBack Provoke StripHate StripRob Stolen TurfWarn Mediate Command GunOut FlySwat Betrayed Trial Guilty CommExpel GpsHate BoxSqueeze ServerMine DearTaken GiftKeep NegotiateNo AboutTraitor GoalRevenge
threat:Demand Threaten EyeGouge Cruel PinYou RipYou HaulOff Lead_ SwearBroken Unhand_
sneer:Insult Bully AboutWeak BareLaugh Humiliate WatchFight Boast_ BareSaw
foul:BadFood Filth CellEat Mould Spew Filthy PeeNeed_
joy:Passed BoxJoy RoomTake Win GiftJoy BaleJoy MikanWant MikanJoy FreeAir SunSee Craft CommFound PlanGo PodJoy CupJoy BaleSteal Loot GiftArmed GoalTravel HomeAgain
glad:Boxed Dressed Wiped Eat Cleaning HelpBack BandageBack DrainOut DearBack Regrown PeeDone MikanFull CommIn PlanYes BoxIn AboutKind GoalFriends BoxThanks BoxCheer AboutShame
fond:Stroked Pocket KnowKind Hug Friend Together Trust Family DearTell BoxBye BoxDream SwearKept Leaving Comfort Calm BoxCalm
proud:Boast Invent BoxClimb Appeal
fun:Play Putty ServerShare RollToy PuttyUse
song:Hum BoxSing
start:Grabbed SleeveTug Found Woken Shake Freed BlindFall Treated TeachBack StripBack LeadSnap RumourBack
wonder:SkySee EndlessSee RoofSee GlassSee Explore LatchFound AboutBoxer Meet
shame:Naked SeeNaked Shy
sorry:Sorry Forgive_ PlotFail BareWorry
chat:Greet GreetBack Chat ChatBack Stroll Look Loan RentBack SorryBack CoolOff MeetOpen WishStayIn WishOutIn WishPark WishShop WishFirstRoof WishByRoad WishWorks WishFarTown WishKitchenRaid WishSunBath WishFeast WishBuild WishWatch WishVisit CitySmell RoadSee BoxWait BoxWhere CommSearch
talk:Guard MediateBack Turf Bandage Climb Stash MoveOn Teach OneOf Forgive BackDown CommandBack KeepRite DearPlace WishClean PlanNo PlanSettled PlanMeet PlanBack PlanSolo CommTest CommAnswer CommOut CommWhen CommLead AboutLeader AboutRich AboutThief GoalBox GoalEase GoalRole GoalLong GoalOwner GoalSurvive GoalLifted NegotiateBack
ask:BoxWish LeadAsk CommAsk ServerWant
care:Help
urge:HumanSwear Retreat Dig Gang
plan:Plot Inform LatchTell Kindled Thief
muse:Mutter Study Muddled Lore WrongLore RumourOld Coat Reload Lead Lick ServerWait
sleepy:Sleepy Nap
toil:Effort TearCloth PullFree
crave:Hungry PeeNeed EatOther CommMissed
haggle:Rent Price Negotiate Swindle BoxSqueezeBack
vow:Sacrifice Vow Keepsake LastReply Spider''')
MOVE = _('''chat:Hail HailBack State Doing Aizuchi ByeBack Bye React Link Box BoxBack Going Give Lack Wind Same OddBack_
ask:AskName AskState AndYou AskPast AskSource AskWhere AskGo AskDoing AskItem AskView AskFelt AskThen Who At IntroAsk When
talk:MyName Where DontKnow Source View Differ Agree Counter Heed Deal Welcome Taught Lesson SameHere So Grasp Intro Swap InviteBack Told ReelTurn ReelEnd Decline LetItBe NotYet PaidBack Excuse DenyIt Theirs WaysBack Ways Save SaveBack Follow
care:Care Ill Pet
sneer:Scorn Scoff NoDeal WontTell Tease
tell:Past PastAt PastFelt PastEnd Tale Tide Reel ReelAt ReelWhen ReelThink ReelOpen
hush:News Secret SecretBack Army ArmyBack Dread
uneasy:Warn Odd OddBack Prey Echo
urge:Alarm Order Rally Urge Stand Ack Lead Propose BreakOff Invite
haggle:Trade Remind Promise
fury:Accuse NoForgive Quar QuarBack
anger:Blame Retort NoTalk Turf Deny
sorry:Admit Forgive
fun:LaughOff Flattered
glad:Praise Thanks IntroBack Free
ache:Pain
sorrow:Mourn MournBack Rag
talk2:OfHuman OfHumanBack HuCall HuWhy HuWish''')
MOVE = {k.rstrip('_'): ('talk' if v == 'talk2' else v) for k, v in MOVE.items()}
OCCASION = {k: v for k, v in OCCASION.items() if not k.endswith('_')}
MOOD = dict(Neutral='chat', Angry='anger', Disgust='foul', Fear='uneasy', Happy='glad', Sad='sorrow', Surprise='wonder')
STRONG = dict(Neutral='talk', Angry='fury', Disgust='foul', Fear='fright', Happy='joy', Sad='weep', Surprise='start')
# who speaks: his manner, whatever the scene
MANNER = {'c': 'なれなれしく、ふざけたような口ぶり。', 'w': '気が弱く、おどおどした口ぶり。', 't': 'ぶっきらぼうで、荒っぽい口ぶり。', 'p': 'ていねいで、ひかえめな口ぶり。', '.': ''}
HUMAN = '人間にむかって、'

SCREAM = re.compile(r'^(う|わ|ぎ|き|ひ|い|あ|お|ぐ|や)(わ|ゃ|や|い|ぁ|あ|ぃ|っ|ー|え|お|ぉ|ん)*[あぁいぃっーおぉえ][…！!？ー]*')
def scene(kind, topic, style, text):
    s = (OCCASION if kind == 'line' else MOVE).get(topic)
    if s is None: s = MOOD[style]
    if kind == 'talk' and s in ('chat', 'talk', 'tell', 'care') and style != 'Neutral':       # the same move said with another heart
        s = dict(Angry='anger', Disgust='foul', Fear='uneasy', Happy='glad', Sad='sorrow', Surprise='wonder')[style]
    return s

def direct(kind, topic, who, style, text, loud=0, take=0):
    """the words with what happens to the voice between them, and the whole in words"""
    s = scene(kind, topic, style, text); whole, begin, inside, end, pace = S[s]
    r = random.Random(zlib.crc32(f'{topic}{who}{text}{take}'.encode()))
    pick = lambda x: r.choice(x.split('|'))
    t = text.strip().replace('　', '')
    hush = loud == 2 or s in ('hush', 'plan')
    t = re.sub(r'…+', '……', t)
    out, n = f'[{pick(begin)}]', 0
    parts = re.split(r'(……[、！？]*|。|！？?|？)', t)
    room = max(1, len(t) // 14)                                                    # a short sentence has room for one breath, not for three
    for i in range(0, len(parts), 2):
        out += parts[i]
        if i + 1 >= len(parts): break
        m = parts[i + 1]; out += m.replace('！', '!').replace('？', '?')
        last = not ''.join(parts[i + 2:]).strip()
        if last: break
        chance = 0.75 if m[0] == '…' else 0.45 if s in ('fright', 'beg', 'scream', 'weep', 'wail', 'dying', 'spent', 'panic', 'burn', 'ache') else 0.18
        if n < room and r.random() < chance and (x := pick(inside)): out += f'[{x}]'; n += 1
    if end and len(t) > 5 and r.random() < 0.40 and (x := pick(end)): out += f'[{x}]'
    if hush: out = f'<whisper>{out}</whisper>'
    if loud == 1 and s not in ('fury', 'scream', 'fall', 'wail'): whole += '大声で叫ぶ。'
    return out, whole + MANNER[who], pace

if __name__ == '__main__':
    from lines import T; import talk
    print('no scene of their own:', [k for k in T if k not in OCCASION], [m for m in talk.ORDER if m not in MOVE])
    print('nothing of the kind:', [k for k in OCCASION if k not in T], [m for m in MOVE if m not in talk.ORDER])
    for k in ('HandNear', 'Torn', 'GriefCry', 'Stroked', 'Plot'): 
        for who, x in T[k][3][:3]: print(direct('line', k, who, T[k][0], x))
