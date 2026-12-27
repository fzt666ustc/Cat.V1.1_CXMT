#pragma once
#include <string>
#include <string_view>
// Mac revision 101, dog-only translations. Cat tables and rotation stay intact.
namespace dogcopy {
struct Pair {const wchar_t* zh;const wchar_t* en;};
inline std::wstring greeting(std::wstring_view key, bool en, const std::wstring& fallback) {
	static const struct {const wchar_t* key;Pair text;} table[] = {
		{L"除夕到，{pet}先送你一声软乎乎的喵！",{L"除夕到，{pet}摇着尾巴给你拜早年啦！",L"Happy Lunar New Year's Eve! A happy tail wag just for you."}},
		{L"听见肚子咕噜了吗？本喵赞成现在出发！",{L"听见肚子咕噜了吗？小狗举爪赞成现在出发！",L"Hear that tummy rumble? This pup votes for lunch!"}},
		{L"喵，刚才在想你的午饭，想得我胡须都翘了。",{L"刚才在想你的午饭，想得我耳朵都竖起来了。",L"Thinking about your lunch just made my ears perk right up."}},
		{L"饭盒一开，刚才还困的小猫都坐直了。",{L"饭盒一开，刚才还犯困的小狗立马坐直了。",L"Your lunchbox opened and this sleepy pup sat right up."}},
		{L"饺子蘸不蘸醋你说了算，猫猫只管报饭点。",{L"饺子蘸不蘸醋你说了算，小狗只管报饭点。",L"Vinegar with your dumplings? Your call. I just announce lunch."}},
		{L"给小馋猫留个谜题，猜你今天选了哪个窗口。",{L"给小馋狗留个谜题，猜猜你今天选了哪个窗口。",L"Give this curious pup a puzzle: which lunch counter did you pick?"}},
		{L"食堂门口见！我的猫爪跑不过你的饭卡。",{L"食堂门口见！我的小短腿跑不过你的饭卡。",L"Meet you by the canteen. Your meal card beats my little paws."}},
		{L"吃完要是有点困，我示范一个标准猫猫蜷。",{L"吃完要是有点困，我示范一个标准小狗趴。",L"Sleepy after lunch? I can show you the coziest puppy nap."}},
		{L"饭后别急着端坐，伸个懒腰学学我的样子。",{L"饭后别急着端坐，像小狗一样好好伸个懒腰。",L"After lunch, try a big puppy stretch before you settle back in."}},
		{L"你说想吃辣，我递纸巾，猫猫团服务到位。",{L"你说想吃辣，我递纸巾，狗狗小队服务到位。",L"Fancy some spice? I'll bring the tissues. Pup service is ready."}},
		{L"去个你一直想试的窗口，回来给我个猫爪评分。",{L"去个你一直想试的窗口，回来给我个爪印评分。",L"Try that lunch counter you've been eyeing. Rate it in paw prints."}},
		{L"今天借你一点猫咪好奇心，看看隔壁桌吃了啥。",{L"今天借你一点狗狗好奇心，看看隔壁桌吃了啥。",L"Borrow my puppy curiosity. What looks tasty at the next table?"}},
		{L"好吃的东西值得点头，猫猫已经预先点上了。",{L"好吃的东西值得摇尾巴，小狗已经先摇上了。",L"Good food deserves a tail wag. I'm wagging in advance."}},
		{L"如果你正帮同事带饭，我奖励你一个猫爪印。",{L"如果你正帮同事带饭，我奖励你一个爪印章。",L"Picking up lunch for a colleague? That earns a little paw stamp."}},
		{L"餐桌话题由你点单，今天想聊电影还是猫？",{L"餐桌话题由你点单，今天想聊电影还是小狗？",L"Pick today's lunch conversation: movies or dogs?"}},
		{L"{pet}举爪报名当饭搭子，自带呼噜背景音。",{L"{pet}举爪报名当饭搭子，自带摇尾巴气氛组。",L"{pet} volunteers as lunch buddy, with nonstop tail wags."}},
		{L"喵喵导航启动，目的地设成你常去的窗口。",{L"小狗导航启动，目的地设成你常去的窗口。",L"Pup navigation is on. Destination: your favorite lunch counter."}},
		{L"猫爪盖章，批准你去吃顿舒舒服服的午饭。",{L"小狗盖章，批准你去吃顿舒舒服服的午饭。",L"Paw stamp granted for one comfortable lunch break."}},
		{L"我的胡须雷达说，你已经开始偷偷想菜单了。",{L"我的小鼻子雷达说，你已经开始偷偷想菜单了。",L"My nose radar tells me you're already thinking about the menu."}},
		{L"小猫友情提醒，筷子也等着上它们的白班。",{L"小狗友情提醒，筷子也等着上它们的白班。",L"Friendly pup reminder: your chopsticks are ready for their day shift."}},
		{L"猫猫的午餐节目开播，第一集叫「出发」。",{L"小狗的午餐节目开播，第一集叫「出发」。",L"The puppy lunch show begins. Episode one: off we go."}},
		{L"本喵发布寻物启事：寻找一份让你笑的午饭。",{L"本汪发布寻物启事：寻找一份让你笑的午饭。",L"This pup is looking for a lunch that will make you smile."}},
		{L"工位短暂切换到托猫服务，主人请安心用餐。",{L"工位短暂切换到小狗看守模式，请安心用餐。",L"Desk-guarding mode is on. Your pup wishes you a lovely meal."}},
		{L"猫猫把午餐频道调好啦，正在播放锅铲小夜曲。",{L"小狗把午餐频道调好啦，正在播放锅铲小夜曲。",L"Lunch radio is tuned in. Now playing a wok-and-spatula serenade."}},
		{L"喵星午餐台提醒你，最重要的嘉宾还没入座！",{L"汪星午餐台提醒你，最重要的嘉宾还没入座！",L"Pup lunch radio reports its guest of honor has yet to sit down!"}},
		{L"周一先伸个懒腰，今天从一个喵开始！",{L"周一先伸个懒腰，今天从摇摇尾巴开始！",L"Stretch first. Monday can start with a happy tail wag!"}},
		{L"周一早会能带枕头吗？{pet}只是问问。",{L"周一早会能带枕头吗？{pet}只是替大家问问。",L"Can I bring a pillow to the Monday meeting? Asking for a pup."}},
		{L"第一封邮件发出去，猫爪就给你比个耶。",{L"第一封邮件发出去，小狗就给你递个爪。",L"Send that first email and you'll get a little paw salute."}},
		{L"{pet}给周二的努力准备了一盒虚拟小鱼干。",{L"{pet}给周二的努力准备了一盒虚拟小饼干。",L"{pet} brought a box of virtual pup biscuits for your Tuesday effort."}},
		{L"要是周五能掏出张免开会券就好了，喵。",{L"要是周五能掏出张免开会券就好了，汪。",L"I wish Fridays came with a no-meeting coupon. Woof."}},
		{L"领一份小猫午后打气，趁热用，喵。",{L"领一份小狗午后打气，摇着尾巴送到。",L"A little afternoon encouragement from your pup. Use it while it's warm."}},
		{L"今晚还有事也记得起来走走，猫都不一直趴着。",{L"今晚还有事也记得起来走走，小狗都不一直趴着。",L"Still working tonight? Get up and stretch. Even dogs take a stroll."}},
		{L"这个点想家里的猫了？它也在等你开饭呢。",{L"这个点想家里的毛孩子了？它也在门口等你呢。",L"Missing your pup at home? It's waiting by the door for you too."}},
		{L"如果今天要值班，{pet}送你一声加油喵。",{L"如果今天要值班，{pet}给你摇尾巴打个气。",L"On duty today? Here's a cheerful wag to cheer you on."}},
		{L"周六的闹钟一响，连猫都替你皱了下眉。",{L"周六的闹钟一响，连小狗都替你耷拉了耳朵。",L"Even your pup drooped its ears when the Saturday alarm rang."}},
		{L"工位没放假，喝水休息还是照常安排喵。",{L"工位没放假，喝水休息还是照常安排好哦。",L"The desk may be working. Water and breaks are still on the schedule."}},
		{L"周六午后事情不少？从最顺手的一件开始喵。",{L"周六午后事情不少？从最顺手的一件开始吧。",L"Busy Saturday afternoon? Start with the easiest thing first."}},
		{L"周日可以把日程写松一点，留个空格画小猫。",{L"周日可以把日程写松一点，留个空格画小狗。",L"Keep Sunday lightly scheduled. Leave a square to doodle a pup."}},
		{L"周日问候送到了，{pet}还附带一声小小的喵。",{L"周日问候送到了，{pet}还附带一声轻快的汪。",L"Your Sunday hello is here, with a soft woof from {pet}."}},
		{L"周日还在岗位上辛苦了，{pet}给你留了一声下班喵。",{L"周日还在岗位上辛苦了，{pet}守在桌角等你收工。",L"Still on shift this Sunday? {pet} saved a happy wag for clocking off."}},
		{L"加班很累吧，{pet}趴在桌角给你按按虚拟小肩膀。",{L"加班很累吧，{pet}趴在桌角替你敲敲虚拟小肩膀。",L"Overtime draining you? {pet} is giving you tiny imaginary shoulder pats from the desk."}},
		{L"灯还亮着，猫还陪着，但咱们争取别在工位待太晚呀。",{L"灯还亮着，小狗还陪着，但咱们争取别在工位待太晚呀。",L"The lamp is on and your pup is here, yet let's still try not to stay too late."}},
		{L"夜班辛苦啦！忙完这一波就放空脑子摸会儿鱼，猫都懂要省电。",{L"夜班辛苦啦！忙完这一波就放空脑子歇会儿，小狗都懂要省电。",L"Tough night shift! Once this wave settles, zone out and save battery—even dogs do it."}},
	};
	for(const auto& item:table)if(key==item.key)return en?item.text.en:item.text.zh;
	return fallback;
}
inline const wchar_t* health(int id,bool en,const wchar_t* fallback) {
	switch(id) {
	case 210:return en?L"Woof. Join me\nfor some water?":L"汪，陪我喝点水吧。";
	case 213:return en?L"A sip of water,\ncourtesy of your pup.":L"小狗请你喝口水。";
	case 214:return en?L"Sip some water\nwhile I wag my tail.":L"喝口水，\n看我摇摇尾巴。";
	case 216:return en?L"Sip water while I\nwiggle my ears.":L"你喝水的工夫，\n我数数耳朵折痕。";
	case 217:return en?L"Sip some water\nbefore you pet me?":L"摸狗之前，先喝口水？";
	case 219:return en?L"Have some water.\nNeed a paw?":L"端杯喝水吧，\n要小狗递爪帮忙吗？";
	case 255:return en?L"Sip water.\nDon't wet your nose!":L"喝口水，\n别沾湿小鼻尖。";
	case 256:return en?L"I'll shake my ears.\nYou sip water.":L"我抖抖耳朵，\n你喝点水。";
	case 257:return en?L"That soft woof means\nhave some water.":L"听见汪了吗？\n是请你喝水。";
	case 259:return en?L"Can't reach. Sip\nsome water for me?":L"爪子够不着，\n替我喝口水？";
	case 286:return en?L"Quiet sip of water?\nNot a peep from me.":L"陪你安静喝口水，\n我乖乖不出声。";
	case 287:return en?L"I ordered water.\nWant a sip?":L"小狗点了杯水，\n分你一口。";
	case 290:return en?L"Pup popping in.\nHave some water.":L"小狗探头，\n只想请你喝水。";
	case 293:return en?L"Show your pup how\nto sip water.":L"喝口水，\n给小狗做个示范。";
	case 315:return en?L"Stand and count\na few happy wags.":L"站起来，\n看我摇几下尾巴。";
	case 318:return en?L"This pup votes for\na standing break.":L"小狗提议，起立休息。";
	case 322:return en?L"Take a slow,\nmini walk with me.":L"慢慢走，\n当陪我遛一小圈。";
	case 340:return en?L"Stretch like\na pup waking up.":L"伸个懒腰，\n像小狗刚睡醒那样。";
	case 364:return en?L"Join your pup for a\nlittle stretch?":L"陪小狗做个伸展操？";
	case 366:return en?L"Go scout a sunny\nspot to stretch?":L"起身找个晒太阳的\n好角落？";
	case 367:return en?L"Have a stretch.\nTail wag optional.":L"伸个懒腰，摇尾可选。";
	case 369:return en?L"Go for a walk.\nShake off the stiffness?":L"起身走走，\n顺便抖抖精神。";
	case 371:return en?L"You're invited on\na puppy stroll.":L"小狗发来一张\n遛弯邀请函。";
	case 400:return en?L"Stretch like a pup,\nthen sip water.":L"跟小狗伸个懒腰，\n再喝口水。";
	case 402:return en?L"Up for a little\nwalk and a sip?":L"起来陪我走两步，\n顺便喝点水？";
	case 404:return en?L"My turn to sit!\nStand and sip.":L"给小狗腾个座，\n站着喝口水吧。";
	case 405:return en?L"Pup-led break!\nStretch and sip.":L"小狗带操，\n伸懒腰，喝口水。";
	case 407:return en?L"Walk with me. Sip\nwhen you're back.":L"陪小狗走走，\n回来喝水。";
	case 409:return en?L"Pup break. Slow\nstretch, small sips.":L"狗狗休息法，\n慢慢伸展，小口喝水。";
	case 426:return en?L"Sip, stand,\nshake out the fluff.":L"喝口水，\n站起来抖抖毛。";
	case 435:return en?L"Take a quick lap,\nthen sip some water.":L"去遛个小弯？\n走一圈再喝水。";
	case 452:return en?L"Stand and sip.\nPuppy cheers!":L"站起来喝口水，\n跟小狗碰个杯。";
	case 467:return en?L"Stretch and sip?\nTwo paws up!":L"伸腰喝水这件事，\n小狗举双爪赞成。";
	case 491:return en?L"Pup's advice?\nStand and sip water.":L"听小狗一句，\n站起来喝点水吧。";
	case 492:return en?L"I'll save your seat.\nStand and sip!":L"小狗替你看着椅子，\n放心起身喝水。";
	case 493:return en?L"Sip, then join me\nfor a quick patrol?":L"喝口水，走两步，\n当陪我巡个逻？";
	case 496:return en?L"Stretch and sip.\nTen out of ten!":L"伸个懒腰，\n喝口水，小狗给满分！";
	case 498:return en?L"Walk and sip.\nCome back for wags.":L"走几步喝口水，\n回来我给你摇尾巴。";
	case 499:return en?L"Join me? Let's\nstand up and sip.":L"小狗发来邀请，\n一起起身喝水？";
	default:return fallback;
	}
}
inline const wchar_t* interaction(int id,bool en,const wchar_t* fallback) {
	switch(id) {
	case 3:return en?L"Desk forecast, showers with a chance of curious pups.":L"桌角阵雨，局部有小狗探头。";
	case 6:return en?L"A shower like that could water the whole desk garden.":L"这么密的雨点，正好浇浇桌边小盆栽。";
	case 18:return en?L"You can have the racetrack. I'll take the cozy dog bed.":L"我把跑道让给你了，软垫留给我。";
	case 22:return en?L"You played the lead. I added that last little woof.":L"主奏是你，最后那声轻汪是我加的。";
	case 23:return en?L"A crunchy biscuit from the audience for our keyboard star!":L"键盘手，请收下观众席扔来的小饼干！";
	case 25:return en?L"That beat was perfect for a puppy tap dance.":L"刚才的节奏好适合小狗踢踏舞。";
	case 28:return en?L"Such a sharp finish! Your pup conductor nearly fell offstage.":L"最后突然一收，指挥小狗差点摔下台。";
	case 34:return en?L"Like treats hitting the bowl. My ears perked right up!":L"像一把狗粮倒进碗里，我耳朵都竖起来了。";
	case 40:return en?L"If speed earned jerky treats, we'd need a bigger snack jar.":L"要是手速能换肉干，咱家得换大零食柜。";
	case 43:return en?L"Blowing on my paw pads. They nearly started smoking!":L"我给爪垫吹吹气，刚刚差点冒烟。";
	case 46:return en?L"My paw pads just played hopscotch on the keyboard.":L"我的小爪垫在键盘上跳了一轮格子。";
	case 50:return en?L"I've decided each little paw needs its own running shoes.":L"我决定给每只小爪都配双跑鞋。";
	case 57:return en?L"That gust nearly blew both of my ears straight back.":L"刚才的风够把我两只耳朵都吹飞起来了。";
	case 64:return en?L"Next stop, the dog bed. Please take me with you!":L"下一站是狗窝，乘客记得带上我。";
	case 75:return en?L"That spell was so fast I only caught the final bark.":L"这段咒语好快，我只学会了最后那一声汪。";
	case 78:return en?L"All that tapping! Were you summoning the desk pup?":L"敲得这么响，是在召唤桌角的小狗吗？";
	case 96:return en?L"I thought a frisbee flew by. Turned out to be your hand!":L"我以为有飞盘飞过，探头一看原来是你的手。";
	case 98:return en?L"So humans get the puppy zoomies too!":L"原来两脚兽也会小狗的突然撒欢呀！";
	case 99:return en?L"Those keyboard sparks moved too fast for my paws.":L"键盘上的小光点跑得好快，差点没追上。";
	case 103:return en?L"That keyboard rocket escaped the gravity of my dog bed.":L"键盘上的小火箭刚刚突破了狗窝引力。";
	case 108:return en?L"The keycaps lined up to make the Puppy constellation!":L"键帽排好队，刚好组成了小狗座！";
	case 121:return en?L"One pup in the audience, four paws for applause!":L"观众只有一只小狗，掌声倒是有四只爪！";
	case 122:return en?L"That was worth hopping up from my bed to see.":L"刚才这段，值得我从软垫上站起来看。";
	case 126:return en?L"Thanks for the improv. This pup loved the show!":L"谢谢这段即兴表演，小狗看得很开心。";
	case 140:return en?L"So quiet now, even the stray fluff has settled.":L"突然好安静，连桌角飘起的浮毛都落地啦。";
	case 141:return en?L"You were so focused, I slowed my tail wag way down.":L"刚才你好认真，我连摇尾巴都放慢了。";
	case 144:return en?L"I saved up all my chatter for one soft woof.":L"我把想说的话攒成了一声轻轻的汪。";
	case 145:return en?L"I even scratched my ear in secret. Did I keep quiet enough?":L"刚才连挠耳朵都是偷偷挠的，没打扰你吧？";
	case 149:return en?L"Such quiet focus, even my yawn came out silent.":L"连小狗打哈欠都没出声的专注时刻。";
	case 151:return en?L"Your keys play the melody. My tail keeps the beat.":L"你的键盘敲主旋律，我的尾巴打节拍。";
	case 152:return en?L"I made up a little puppy waltz to that rhythm.":L"我跟着这段节奏，编了一首小狗圆舞曲。";
	case 157:return en?L"There's my cue! Time to add a cheerful woof.":L"你一停，正好轮到我接唱一声汪。";
	case 158:return en?L"I'd call that tune “The Pup at the Desk.”":L"这个旋律我想取名叫《工位上的小狗》。";
	case 162:return en?L"I tucked the runaway tennis ball back into its basket.":L"我把滚远的小网球乖乖叼回筐里去了。";
	case 169:return en?L"With me guarding the keys, no paper ball can get away.":L"键盘旁有我这只守卫犬，纸团就别想乱跑。";
	case 183:return en?L"A paw medal for all that focused typing.":L"给认真敲键盘的你颁一枚爪印勋章。";
	case 194:return en?L"I've been doodling little bones on my staff badge.":L"刚刚我在给自己的小工牌画小骨头。";
	case 195:return en?L"The most focused human has the best-behaved desk pup.":L"工位上最认真的人，旁边有最乖的小狗。";
	case 197:return en?L"I'll ask Walk HQ to let us share a desk for good.":L"我要向遛弯总部申请和你长期同桌。";
	case 199:return en?L"Another row of paw prints on my time card.":L"小狗的出勤记录上，又多了一串爪印。";
	case 202:return en?L"Even the little desk sprout nodded along to that steady typing.":L"你敲得那么稳，桌边的小草也跟着点头。";
	case 217:return en?L"So many little beats, enough to make a puppy puzzle.":L"这么多小小的节拍，正好拼成一幅小狗拼图。";
	case 218:return en?L"I folded a pair of paper puppy ears while I listened.":L"我一边听一边折纸，折出两只垂垂的小狗耳。";
	case 233:return en?L"With you at the helm, I'm a very content ship's pup.":L"你掌舵的时候，我就安心当只船长小狗。";
	case 236:return en?L"We drifted down the keyboard all the way to Treat Island.":L"这一趟顺着键盘漂，竟然到了零食岛。";
	case 243:return en?L"Can little paws learn such a steady rhythm too?":L"小爪垫也能练出这么稳的节奏吗？";
	case 245:return en?L"I tried it. Gentle taps and firm presses really do sound different.":L"我试过了，轻拍键帽和使劲按真的不一样。";
	case 247:return en?L"After all that typing, do you get keycap prints on your paws?":L"敲了这么久，爪垫上会印出键帽花纹吗？";
	case 248:return en?L"Listen closely. A few puppy taps snuck into that beat.":L"细细听，刚才里面混了几下小狗拍爪。";
	case 249:return en?L"I admire how steady you stay on that mouse without getting distracted.":L"我最佩服你能稳稳握住鼠标，一点不分神。";
	case 273:return en?L"I practiced writing my name in the air with my nose.":L"刚才我用鼻尖在空中练习写自己的名字。";
	case 278:return en?L"My puppy textbook has your picture under “Patience.”":L"在我的小狗课本里，耐心这课就画着你。";
	case 280:return en?L"If pups had study hall, I'd sit right behind you.":L"要是小狗也有自习课，我就坐在你后排。";
	case 282:return en?L"I used my ears as clock hands. Almost made a pinwheel!":L"我用耳朵当指针，差一点转成了风车。";
	case 284:return en?L"I counted your taps and lost count of my tail wags.":L"我数着键盘声，忘了数自己摇了几下尾巴。";
	case 287:return en?L"I tucked that quiet stretch into my puppy scrapbook.":L"我刚才把一段安静收进了小狗纪念册。";
	case 289:return en?L"I thought I just blinked. Did my fluffy tail grow?":L"我以为只过了一眨眼，尾巴毛都长长了吧。";
	case 292:return en?L"I circled my bed until it was comfy while you typed that bit.":L"我刚把小垫子转圈铺平，正好听你敲了这一段。";
	case 293:return en?L"Anywhere I hear your keyboard feels right for a dog bed.":L"这里有你的键盘声，狗窝摆哪儿都合适。";
	case 298:return en?L"This little pup just rested its chin on two paws.":L"这只小狗刚刚把下巴稳稳搁在了两只爪上。";
	case 304:return en?L"One crisp dog biscuit for a pinch of your patience?":L"我想拿一块最香的小饼干，换你一小撮耐心。";
	case 306:return en?L"Some patience runs too deep even for a pup's nose.":L"有些耐心藏得很深，连小狗鼻子都闻不完。";
	case 307:return en?L"Can I pack some of that focus for my next game of fetch?":L"这股专注要是能分装，我想带一袋去接飞盘。";
	case 309:return en?L"You have your own pace. This pup thinks it suits you.":L"你有你的速度，小狗觉得刚刚好。";
	case 315:return en?L"You typed patiently while I fluffed my tail to perfection.":L"你刚才敲得很有耐心，我把尾巴抖得蓬蓬松松。";
	case 318:return en?L"I almost curled into a little donut on my bed just now.":L"刚才我差点在软垫上转成一个小甜甜圈。";
	case 322:return en?L"I sniff my water first. You can go straight for a sip.":L"小狗喝水前要闻一下，你可以直接喝一口。";
	case 338:return en?L"A happy head tilt from me. Feel free to blink back.":L"小狗朝你歪歪头，收到可以眨眨眼回应我。";
	case 342:return en?L"Let your shoulders settle like my two front paws.":L"把肩膀放松一点，就像小狗放下两只前爪。";
	case 344:return en?L"Put down that mountain for a moment. A pup will do.":L"这会儿不用扛整座山，肩边留只小狗就行。";
	case 353:return en?L"My paws are warm. Want to rub your palms together?":L"我的爪垫是暖的，你的手心呢？搓一搓？";
	case 355:return en?L"Relax one finger at a time, like a pup settling its paws after a stretch.":L"一根一根松开手指，像小狗伸完懒腰放松前爪。";
	case 363:return en?L"I'll go first. A good puppy stretch starts with a big bow.":L"我先示范一下，小狗伸懒腰得先压低前肩。";
	case 382:return en?L"Breathe out slowly. Want my tail to keep the rhythm?":L"你慢慢呼气，我摇着尾巴帮你打拍子？";
	case 395:return en?L"Dogs circle a new bed three times. Take a moment to get comfy too.":L"小狗换个窝都要转三圈，你也可以调调坐姿。";
	case 415:return en?L"Time for a quick shake-off. Want to freshen up too?":L"小狗抖毛放松时间到，你也起身活动下吗？";
	case 421:return en?L"What color is the sky now? Take a look for your desk pup.":L"窗外的天是什么颜色啦？替桌角的我看看。";
	case 443:return en?L"Listen around for a moment—anything calm to rest your ears on?":L"听一听周围，有没有适合放空一会儿的白噪音？";
	case 457:return en?L"Let's gather those bouncing thoughts back into their basket.":L"陪我把脑袋里乱滚的小球轻轻收进筐里吧。";
	case 461:return en?L"Chin on my paws here. Want a little breather too?":L"我把下巴搁在爪子上歇着了，你也喘口气吧。";
	case 462:return en?L"While I rest quietly here, take a moment for yourself.":L"趁我乖乖趴着，你也给自己留点小空闲。";
	case 465:return en?L"Lean back and rest a bit. I'll guard the desk meanwhile.":L"我的软垫借你靠一靠，歇够了再还。";
	case 468:return en?L"Care to practice the fine puppy art of daydreaming in the sun?":L"要不要和我一起练习小狗最擅长的发呆晒太阳？";
	case 469:return en?L"Three tail wags. Just enough time to ease back in your chair.":L"我摇三下尾巴，够你慢悠悠地靠回椅背啦。";
	case 470:return en?L"A cozy fluffy spot for your mind to rest on.":L"小小一块绒毛垫，专门借给主人放放空。";
	case 471:return en?L"Doodle a circle on paper. Can you turn it into a puppy?":L"给纸上随手画个小圈，看看能不能添成小狗。";
	case 481:return en?L"Right there, just a smidge to the left.":L"嗯，就这儿，手指往左挪一点点。";
	case 502:return en?L"A very shy little pup lives under my ear.":L"我耳朵里住着一只容易害羞的小狗。";
	case 504:return en?L"Now that you've patted my ears, you speak fluent dog.":L"摸过耳朵的小手，准能听懂小狗的心思。";
	case 512:return en?L"That tail wag is my reply.":L"摇摇尾巴，是我给你的回信。";
	case 514:return en?L"A happy wiggle just ran from my chest straight to my tail.":L"开心劲儿从胸口一路跑到尾巴尖。";
	case 515:return en?L"Your hand sets this pup's tail into happy mode.":L"你的手搭上来，小狗立马开启摇尾模式。";
	case 517:return en?L"There's a jelly bean tucked inside every tail wag.":L"我的每次摇尾巴里，都藏着一颗小糖豆。";
	case 518:return en?L"A soft woof and a big wag nearly bumped into each other.":L"轻汪和摇尾巴一起出来，差点撞了车。";
	case 520:return en?L"One pat and my tail tells you everything.":L"小狗的心情，摸一下看尾巴就知道。";
	case 521:return en?L"If tail wags had colors, that one would be honey gold.":L"要是摇尾巴有颜色，这一下是蜜糖色。";
	case 523:return en?L"You tuned me straight to the happy channel.":L"这一下，把我调到开心频道啦。";
	case 524:return en?L"A happy wag from {pet}, right through the screen.":L"{pet}的欢喜摇尾巴，隔着屏幕也送你。";
	case 525:return en?L"I tried to say thanks. All I could do was wag.":L"我试着说谢谢，结果光顾着摇尾巴了。";
	case 526:return en?L"Paws up! High five!":L"小爪子举起来，跟你击个掌！";
	case 529:return en?L"Sitting nice and still with a paw ready for you.":L"我已经乖乖坐好，把小爪递给你啦。";
	case 533:return en?L"I nearly spun in a happy little circle just then.":L"刚才开心得差点原地转个圈。";
	case 534:return en?L"I'll trade you a gentle ear wiggle for that.":L"我拿最软的垂耳朵跟你交换。";
	case 551:return en?L"Tail straight! I'm ready for my good pup ID photo.":L"我把尾巴摆正，拍张乖狗证件照。";
	case 554:return en?L"Jealous of my built-in happy metronome?":L"这根自带节拍的小尾巴，羡慕吧？";
	case 556:return en?L"My nose leaned forward to say hello.":L"小鼻尖往前探了探，想跟你打个招呼。";
	case 557:return en?L"Careful, my boopy nose might tickle you.":L"小心哦，我的湿鼻尖会蹭你痒痒。";
	case 558:return en?L"The ear on this side picked up a smile.":L"这边的耳朵也沾上了一点笑意。";
	case 559:return en?L"My tail drew a circle. A perfect serving of joy.":L"我拿尾巴画了个圈，这份喜欢刚刚好。";
	case 560:return en?L"If you spot a stray bit of fluff, make a wish on it.":L"要是掉了一根软绒毛，记得拿去许愿。";
	case 563:return en?L"Are you hiding a biscuit in that hand?":L"你手上有没有偷偷藏小饼干？";
	case 565:return en?L"An imaginary butterfly landed right on my nose.":L"鼻尖上停了一只想象中的小蝴蝶。";
	case 568:return en?L"My ear radar keeps pointing your way.":L"我的耳朵雷达只向你这边偏。";
	case 573:return en?L"With hands like that, you could run a puppy spa.":L"你这手艺，可以开家狗狗美容店啦。";
	case 575:return en?L"A little pup fluff and we're wearing matching outfits.":L"沾了一点狗毛就算穿了同款哦。";
	case 576:return en?L"I fluffed myself up to your favorite level of coziness.":L"我努力把自己抖成了你喜欢的蓬松度。";
	case 579:return en?L"Last step before a walk, a pat from you.":L"小狗出门前的最后一步，找你摸摸。";
	case 586:return en?L"Woof? Oh, it's you! Come on in.":L"汪？原来是你呀，快进来坐。";
	case 587:return en?L"Right here, just a hand's reach away.":L"小狗在呢，伸手就能找到。";
	case 590:return en?L"The moment you reach out, my tail knows it's time to say hi.":L"你一伸手，我就知道该摇尾巴打招呼了。";
	case 594:return en?L"A happy little puppy head-tilt just for you.":L"给你一个小狗式的歪头礼。";
	case 597:return en?L"Just in time. I have a spare paw shake to give away.":L"来得正好，我这儿有个握手礼要送人。";
	case 605:return en?L"You found my built-in hand warmer.":L"小狗自带暖手功能，你试对地方啦。";
	case 609:return en?L"One pup and one hand make a cozy little heater.":L"一只小狗加一只手，正好凑个小火炉。";
	case 618:return en?L"I'll split my jerky treat. You get the bigger half.":L"我把小肉干掰成两半，大的给你。";
	case 622:return en?L"I've added pats to my treat wish list.":L"我的零食愿望单里多了一项摸摸。";
	case 623:return en?L"Try a bite of this bone-shaped cookie.":L"给你尝一口骨头形的小饼干。";
	case 624:return en?L"Fresh warm pup bun! Give it a gentle pat.":L"暖呼呼的小狗面包，欢迎摸摸看。";
	case 625:return en?L"Nice ear-rub technique. This pup approves.":L"揉头手法不错，小狗表示很满意。";
	case 629:return en?L"I'd trade my last biscuit for that pat.":L"我愿意拿最后一块饼干换刚才那一下。";
	case 630:return en?L"Tea party? I'll bring the puppy biscuits.":L"要开个小茶会吗？我带小骨头饼干。";
	case 632:return en?L"A gentle head tilt means I love you in dog.":L"我慢慢歪个头，这是狗狗里的喜欢。";
	case 640:return en?L"See? This is what a puppy smile looks like.":L"你看，小狗笑起来是这个样子的。";
	case 646:return en?L"One puppy pat earns you a little extra luck!":L"摸到小狗，今天多一份小运气！";
	case 647:return en?L"Here's a lucky charm in the shape of a paw.":L"我送你一枚爪印形的护身符。";
	case 648:return en?L"My wish for you is to meet kind people.":L"小狗替你许愿，愿你遇到好脾气的人。";
	case 652:return en?L"Your lucky pup fortune says it's a good day for joy.":L"要抽一张好运签吗？上面写着宜开心。";
	case 655:return en?L"My fluffy bookmark brings luck to any page.":L"这枚绒毛书签，夹在哪页哪页就顺。";
	case 657:return en?L"Have a little of my endless puppy energy.":L"偷偷分你一点小狗撒欢的好体力。";
	case 660:return en?L"One lucky paw shake to bring you a nice surprise.":L"小狗抬爪握个手，给你招点小惊喜。";
	case 661:return en?L"Pat received. Your desk pup is on duty!":L"收到摸摸，工位上的小狗到岗啦。";
	case 665:return en?L"I'd love a photo of us on my work badge.":L"狗狗工作证上，想加一张咱俩合照。";
	case 666:return en?L"My specialty is turning pats into good moods.":L"本汪的特长是把摸摸变成好心情。";
	case 675:return en?L"Press here to renew our desk buddy contract.":L"请在这里按个手印，续约狗狗搭档。";
	case 680:return en?L"The little pup you patted likes you right back.":L"你碰到的这只小狗，刚好也喜欢你。";
	case 685:return en?L"This soft little woof is just for you.":L"这声轻轻的汪，只给你一个人听。";
	case 689:return en?L"A dog needs no reason to be fond of you.":L"小狗喜欢你，用不着什么理由。";
	case 691:return en?L"Guess how many soft hairs brushed your hand!":L"猜猜刚才有几根绒毛蹭到你？";
	case 693:return en?L"You played paper, I played paw. Who wins?":L"你出布，我出小爪，这局怎么算？";
	case 695:return en?L"You found me first in this round of hide-and-seek.":L"这回捉迷藏，是你先找到我。";
	case 696:return en?L"One nose boop and it's your turn to be the pup!":L"跟你碰一下鼻尖，换你当小狗！";
	case 697:return en?L"I almost chased your hand like a flying disc.":L"我差点把你的手当成飞盘追过去。";
	case 699:return en?L"Guess which ear I'm hiding a secret in.":L"我藏了一句悄悄话，你猜藏在哪只耳朵？";
	case 702:return en?L"You win! Pick a puppy smile as your prize.":L"你赢啦，选一个小狗表情当奖品吧。";
	case 703:return en?L"One step closer and you'll find my secret hideout.":L"再往前一步，就到小狗的秘密基地了。";
	case 704:return en?L"You just unlocked my bashful pose.":L"你刚刚解锁了小狗的害羞姿势。";
	case 711:return en?L"A pup peeks out of the garden and catches a raindrop.":L"小狗探出花丛，接到了第一滴春雨。";
	case 712:return en?L"A spring breeze of a pat set my ears swaying.":L"这一摸像春风，连耳朵都想轻轻晃。";
	case 713:return en?L"Give me a pat and up pops a cheerful pup.":L"你来摸摸，小蘑菇狗就冒头。";
	case 718:return en?L"That pat counts as a park stroll together.":L"摸过这只小狗，就算一起逛过公园啦。";
	case 719:return en?L"It's lovely having you look after this little pup.":L"今天的小狗有你来照料，真好。";
	case 722:return en?L"One touch and the brave guard dog turns into a total sweetheart.":L"一只手落下来，威风大狼狗秒变乖宝宝。";
	case 724:return en?L"You woke me up inside a puppy sticker.":L"你把我从一张小狗贴纸里摸醒啦。";
	case 728:return en?L"Your pat just gave me zoomies speed for a bit.":L"你摸过的小狗，暂时获得超快奔跑buff。";
	case 734:return en?L"What a magical way to make a pup sit still.":L"这股神奇的力量，能让小狗瞬间变乖。";
	case 736:return en?L"A tiny flower tied with a grass blade, just for you.":L"送你一朵用小草扎起来的小花。";
	case 739:return en?L"I drew you a puppy. It looks a bit like me.":L"我给你画了一只小狗，长得有点像我。";
	case 740:return en?L"Take a turn tossing my tennis ball. Let's play together.":L"这只小网球分你来抛，咱们一起玩。";
	case 741:return en?L"Here's an open pass for your next visit to Puppy Park.":L"我送你一张随时来看小狗的公园票。";
	case 742:return en?L"You can have the first snowflake I ever caught.":L"小狗收藏的第一片雪花，送你啦。";
	case 744:return en?L"I've only napped on this cushion once. Half of it is yours.":L"这块软垫我只趴过一回，分你一半。";
	case 747:return en?L"A thank-you card signed with my own paw.":L"回礼是一张小狗亲手按爪的感谢卡。";
	case 753:return en?L"You just patted a very distinguished dog.":L"刚才你摸到的是一只很有派头的小狗。";
	case 755:return en?L"Serious pup here. My wagging tail has other plans.":L"严肃的小狗，尾巴有点不听话。";
	case 760:return en?L"All that brushing paid off. Someone noticed!":L"这身毛没白梳理，终于有人欣赏啦。";
	case 764:return en?L"Now I have something to brag about to the dog next door.":L"这下我可以跟隔壁小狗炫耀啦。";
	case 767:return en?L"I scooted half a nose closer to you.":L"我朝你这边挪了半个鼻尖的距离。";
	case 781:return en?L"Tail wag on max speed! Can you see the blur?":L"尾巴摇到最大档啦，看见残影没？";
	case 782:return en?L"Two more pats and my tail could power a little fan.":L"再摸两下，我的尾巴就能带动小风扇。";
	case 783:return en?L"I can't find a pause in this streak of tail wags.":L"这一串摇尾巴，都没找到停顿的地方。";
	case 785:return en?L"Wag, wag, wag! I'm about to take off!":L"摇呀摇呀，开心得快要原地起飞啦！";
	case 786:return en?L"Your back-and-forth strokes gave my tail a beat.":L"你一来一回，我的尾巴也有了节拍。";
	case 788:return en?L"Keep that up and the dog next door will start wagging too.":L"你这么摸，隔壁的小狗也要跟着摇尾巴了。";
	case 789:return en?L"My woof got completely overtaken by happy wags.":L"我刚想说话，结果全变成摇尾巴了。";
	case 790:return en?L"This happy wiggle could reach all the way across the desk.":L"这股开心劲儿可以从桌子这头荡到那头。";
	case 791:return en?L"Was that a tiny hiccup right in the middle of my wag?":L"摇尾巴摇到半截，怎么还打了个小嗝儿？";
	case 792:return en?L"I tried to play it cool. My ears gave me away.":L"我试着装淡定，耳朵还是先暴露了。";
	case 793:return en?L"Unlimited power from this tail-wag generator!":L"主人，这台摇尾发电站可以一直续杯。";
	case 794:return en?L"I'm about to melt right into a nap from all these rubs.":L"我都快被你揉得舒服睡着了。";
	case 799:return en?L"Got room for a puppy sticking right by your side?":L"你有空带一只黏在手边的小狗吗？";
	case 809:return en?L"Two more pats and I'll be a puppy pancake!":L"再摸两下，我就要瘫成狗饼啦！";
	case 811:return en?L"I started out a pup. Now I'm a puddle of joy.":L"一开始我还是只小狗，现在是一滩快乐。";
	case 812:return en?L"Oh dear, the puppy pudding won't stop wobbling.":L"糟糕，小狗布丁开始晃个不停。";
	case 817:return en?L"One very proper pup, slowly melting into fluff.":L"一只端端正正的小狗，逐渐失去棱角。";
	case 829:return en?L"Have you been practicing how to spoil pups in secret?":L"主人，你是不是背着我练过哄小狗呀？";
	case 845:return en?L"You've smoothed my fur better than a fresh brushing.":L"你把我的毛顺得比吹风机吹完还服帖。";
	case 846:return en?L"A few more rubs and I could pass for a fluffy pom-pom.":L"再揉一揉，我就能冒充一颗小绒球啦。";
	case 847:return en?L"That brushing technique deserves a five-star review.":L"这套顺毛手法，值得颁个五星好评。";
	case 848:return en?L"There's enough fluff on your sleeve for another puppy.":L"摸了这么久，衣袖上能再拼只小狗了。";
	case 855:return en?L"Try this side. Right behind the ear is the magic spot.":L"摸摸这边，耳朵根后面最舒服啦。";
	case 866:return en?L"All those pats brought the frisbee from my dreams closer.":L"揉着揉着，我梦里的飞盘都飞过来了。";
	case 871:return en?L"Promise you won't laugh if I start snoring?":L"要是我打个小鼾，你可别笑我呀。";
	case 881:return en?L"This puppy piano only plays one note. Woof!":L"你弹的这架小狗琴只会响一个音，汪！";
	case 884:return en?L"Listen! My tail tapping the desk is playing backup.":L"听，尾巴拍桌沿在给我们伴奏呢。";
	case 887:return en?L"I'll stretch that happy sigh a little longer to keep up.":L"我把这声轻汪拉长一点，才跟得上你的手。";
	case 893:return en?L"Rub my head and I'll offer both paws right back.":L"你揉我的头，我就把两只爪都搭上来。";
	case 895:return en?L"My front paws started doing happy tippy-taps all on their own.":L"两只前爪一前一后，已经在踏步开心了。";
	case 896:return en?L"So evenly patted! This fluffy pup is extra cozy.":L"揉得太匀了，这只小狗包肯定松软。";
	case 897:return en?L"Chin resting right in your palm. I'm not moving!":L"我把下巴往手心一搁，准备赖着不动啦。";
	case 898:return en?L"One more rub and we can shape two floppy puppy ears.":L"再揉一圈就能捏出两只垂垂的小狗耳了。";
	case 899:return en?L"The puppy hand-warmer shop is serving just you today.":L"小狗暖手铺今天只招待你一个人。";
	case 900:return en?L"Watch out for the tips of my ears!":L"别把耳朵尖也一起揉乱呀。";
	case 901:return en?L"I'll stamp a little paw flower right on your palm.":L"我给你按个小爪花，留在手心里。";
	case 903:return en?L"How about squishing this soft pup into a little dumpling?":L"手感这么好，要不要把我揉成小团子？";
	case 905:return en?L"Enough rubs! Save some fluff for my guard-dog look.":L"揉够啦，留点蓬松给我装威风。";
	case 906:return en?L"Paw by paw, I'll bring you a soft little cloud.":L"左爪搭完右爪搭，给你攒片软软的云。";
	case 913:return en?L"I'll pretend to dodge so you can enjoy catching me.":L"我假装躲一下，给你点逗小狗的乐趣。";
	case 914:return en?L"Last place again in the puppy tickle contest!":L"小狗耐痒大赛，我又是倒数第一。";
	case 925:return en?L"You're awfully good at making doggie friends.":L"主人，你也太会和小狗交朋友了。";
	case 926:return en?L"Make yourself at home. You're always welcome on my rug.":L"别客气，你已经是我们狗窝的常客了。";
	case 929:return en?L"So many pats! I'm claiming you as my favorite packmate.":L"摸这么久，我要把你认作同窝小伙伴啦。";
	case 933:return en?L"Your hand has joined my circle of canine friends.":L"你这只手，已经混进我的狗狗朋友圈啦。";
	case 934:return en?L"You can have the best spot on my favorite blanket.":L"我愿意把最软的小毯子让给你坐。";
	case 935:return en?L"Watch a dignified dog turn into a total cuddlebug!":L"欢迎观看小狗从端庄到撒娇的全过程。";
	case 939:return en?L"Three curtain calls and the audience is still petting.":L"小狗谢幕三回，观众还在摸头。";
	case 941:return en?L"Need a pup who can roll over for this scene? Pick me!":L"这场戏缺一只会打滚的小狗，我来！";
	case 944:return en?L"The pup on stage forgot all about guard duty.":L"台上这只小狗好像忘了自己还要站岗。";
	case 945:return en?L"Next scene, you play the pillow and I'll play the pup.":L"下一幕，你演靠枕，我演小狗。";
	case 953:return en?L"Let's stay close. I love this cozy kind of quiet.":L"就这样挨着吧，小狗喜欢热闹的安静。";
	case 956:return en?L"Is there room for one more pup beside your sleeve?":L"袖子旁边还有没有一只小狗的位置？";
	case 963:return en?L"Can I get a yearly pass for these puppy massages?":L"你这套狗狗按摩，能办张年卡吗？";
	case 976:return en?L"Don't forget your tip. I saved a pocketful of biscuits.":L"别忘了收小费，我攒了一兜小饼干。";
	case 985:return en?L"A touch more magic and I'll understand the birds outside!":L"再给一点点魔法，我就能听懂小鸟说话了。";
	case 986:return en?L"My joy jar's full. Bring yours to catch the overflow!":L"小狗的快乐罐子满了，快拿你的来接。";
	case 991:return en?L"Oh, it's so quiet I can hear my tail brushing the desk!":L"咦，安静下来都能听见尾巴扫过桌面的声音。";
	case 992:return en?L"I had my barks on mute for a bit.":L"刚刚我把汪汪声调成了静音。";
	case 993:return en?L"I bet we could hear a single biscuit crumb drop right now.":L"这会儿掉一颗狗粮都能听见吧。";
	case 994:return en?L"This little hush feels like snow on my paws.":L"这一小段安静，像雪落在爪垫上。";
	case 996:return en?L"I think there's a tiny soft woof hiding in the quiet.":L"安静里好像藏着一声小小的汪。";
	case 1004:return en?L"Here's a puppy face to gaze at as long as you like.":L"借你一张小狗脸，想看多久都行。";
	case 1007:return en?L"I missed my chance to say hi earlier. Woof!":L"刚才没来得及打招呼，现在补一声汪。";
	case 1010:return en?L"Human present. Pup present. Team complete.":L"人类搭档还在，小狗搭档也在。";
	case 1016:return en?L"Who was on duty? The pup sitting up so straight.":L"刚刚谁在值班？是这只坐得端端正正的小狗。";
	case 1018:return en?L"I nearly mistook my badge for a biscuit.":L"我的工牌差点被我当小饼干叼走。";
	case 1019:return en?L"In dog years of keeping company, I'm a veteran.":L"要是按陪伴算工龄，我也算老搭档啦。";
	case 1024:return en?L"Watch my magic trick. Ears down and poof!":L"要看小狗变魔术吗？趴下盖耳朵，隐身！";
	case 1027:return en?L"A little hop trick. Ready, set, woof!":L"趁现在偷偷表演个原地起跳，预备，汪！";
	case 1028:return en?L"Room for a pup curled up nice and neat?":L"有空位给一只乖乖趴好的小狗吗？";
	case 1029:return en?L"I just played hide-and-seek with the cursor.":L"刚刚偷偷跟光标玩了场捉迷藏。";
	case 1031:return en?L"A paw-print flower for all your effort!":L"辛苦啦，送你一朵爪印小红花。";
	case 1033:return en?L"A paw medal for all that concentration!":L"给刚才那么认真的你，颁一枚爪印勋章！";
	case 1041:return en?L"I found out my own floppy ears can tickle my cheeks.":L"刚才我发现，垂耳朵晃起来也会蹭到自己。";
	case 1045:return en?L"I just nicknamed you the Pup's Champion.":L"我刚给你取了个外号，叫狗狗靠山。";
	case 1046:return en?L"Word is, the pup in the corner really likes you.":L"有个小道消息，桌角的小狗特别喜欢你。";
	case 1047:return en?L"I nearly sneezed. Good thing I twitched my nose in time.":L"刚刚差点打喷嚏，幸好先揉了揉鼻尖。";
	case 1048:return en?L"My treasure chest is full of favorite tennis balls.":L"小狗的小金库里，其实全是心爱的小球。";
	case 1051:return en?L"Could I make dumplings with savory treats?":L"刚才一直在想，肉干能不能包进饺子里？";
	case 1052:return en?L"Half a cookie for you. Take the half with ears.":L"分你半块饼干，有小狗耳朵的那一半。";
	case 1055:return en?L"In the quiet I noticed a crumb on my chin.":L"安静下来才发现，嘴边还有一粒饼干渣。";
	case 1056:return en?L"I'd open a bakery selling only paw-shaped treats.":L"我要开家小店，只卖爪印形状的点心。";
	case 1057:return en?L"An important question. Who gets to open the treat jar?":L"突然想起一件大事，零食罐盖子该谁开？";
	case 1062:return en?L"Desk forecast. Mostly sunny with a chance of happy pups.":L"桌角天气预报，局部有狗，偶尔晴朗。";
	case 1066:return en?L"Which way does a puppy-shaped cloud's tail point?":L"要不要猜猜，小狗云的尾巴朝哪边？";
	case 1067:return en?L"If a breeze comes by, I'll send you a cheerful woof on it.":L"风要是经过，我就托它捎声汪给你。";
	case 1068:return en?L"Little storm over. Every bit of ear fluff accounted for!":L"刚才的小风暴过去啦，耳朵毛一根都没乱。";
	case 1080:return en?L"My tail and I agreed it gets to say hello next.":L"我跟尾巴商量好了，下一回打招呼归它。";
	case 1081:return en?L"Got room for a little hello from a pup?":L"现在方便接收一只小狗的问候吗？";
	case 1082:return en?L"Fancy a one-sentence puppy story?":L"想不想听我讲个只有一句话的小狗故事？";
	case 1086:return en?L"I've saved up a big tail wag. Want the short version?":L"我攒了一肚子的开心，要听迷你版吗？";
	case 1087:return en?L"Got an open lawn? Let's go toss a frisbee.":L"要是有块空草坪，咱俩去扔飞盘吧。";
	case 1089:return en?L"Want to be captain? I'll keep watch at the bow.":L"你要当船长吗？我负责在船头迎风站岗。";
	case 1092:return en?L"Could a paper clip double as a puppy hurdle?":L"我在想，回形针能不能当小狗跨栏。";
	case 1096:return en?L"That mouse pad looks perfect for the Puppy Olympics.":L"鼠标垫这么平，适合办小狗运动会。";
	case 1098:return en?L"What's missing from this desk? A tiny frisbee ready to fly!":L"桌角还缺点什么呢？一颗待扔的小飞盘！";
	case 1101:return en?L"Time to get both of my ears sitting just right.":L"趁这会儿，把两只耳朵摆对称。";
	case 1106:return en?L"One second. Let me shake this cowlick flat.":L"等一下，我先把头顶翘起来的呆毛抖平。";
	case 1107:return en?L"Counting my toes, I nearly counted the pads too.":L"刚才数了一遍脚趾，差点把爪垫也算上。";
	case 1108:return en?L"I'd rest my paws, but I love guarding your little mouse.":L"想把爪子搭膝头，又舍不得放下小鼠标。";
	case 1110:return en?L"This fuzzy uniform takes plenty of fluffing up.":L"这身毛茸茸的制服，还是得天天抖蓬松呀。";
	case 1112:return en?L"A tiny pup hum for you. Hmm-hmm-hmm.":L"来一段不吵人的小狗哼唱，嗯哼哼～";
	case 1115:return en?L"My tummy and my tail just sang a duet.":L"我的肚子跟尾巴刚刚合唱了一段。";
	case 1116:return en?L"A little intermission song by {pet}. Arooo!":L"幕间小曲由{pet}献唱，汪呜～";
	case 1119:return en?L"Maybe quiet sounds like a gentle ear twitch.":L"如果安静有旋律，大概是耳朵轻轻动吧。";
	case 1120:return en?L"Sound check. Can you hear this tiny woof?":L"我在试音，小小一声汪，听得见嘛？";
	case 1122:return en?L"Here's a puppy coupon. Drop by anytime!":L"给你递一张小狗券，随时可以来找我。";
	case 1124:return en?L"Catch! A tennis ball that rolls right back into your palm.":L"接住！一颗会自己滚回你手心的小网球。";
	case 1125:return en?L"I sent you a letter sealed with a single paw print.":L"给你寄了封信，里面就一枚小爪印。";
	case 1128:return en?L"An invisible cushion for you. Warm and fluffy on contact.":L"送你个隐形抱枕，靠上去暖乎乎的那种。";
	case 1131:return en?L"A sunny park kingdom nearly crowned me king.":L"刚才有个草坪王国，差点选我当国王。";
	case 1133:return en?L"The tennis ball and I made a deal. No rolling, no chasing.":L"刚跟地上的小滚球谈妥，它不逃，我不追。";
	case 1137:return en?L"A frisbee and I bet on who'd move first.":L"我和飞盘打了个赌，看谁先动。";
	case 1138:return en?L"I went treasure hunting in a dream and dug up a tiny sock.":L"刚才去梦里寻宝，挖到一只小袜子。";
	case 1140:return en?L"I added a skylight to my doghouse for shooting stars.":L"我给小木屋开了扇天窗，方便看流星。";
	case 1148:return en?L"You do your thing. I'll rest right here. Perfect.":L"你看你的，我趴我的，刚刚好。";
	case 1154:return en?L"A whole pup fits between two busy moments!":L"忙碌的缝隙里，居然能装下一整只小狗。";
	case 1155:return en?L"I was spinning like a top. Now I'm a calm pup again.":L"刚才忙得像陀螺，这会儿终于坐回乖狗。";
	case 1158:return en?L"I'd label this little gap “Pup inside.”":L"空出来的这一格，我想写上「有狗」。";
	case 1163:return en?L"A guest appearance from your lucky desk pup!":L"我来客串一下你桌面上的幸运小狗。";
	case 1165:return en?L"My only line was “woof.” I nearly forgot it.":L"我的台词只有一声汪，差点给忘了。";
	case 1168:return en?L"Playing a cool dog is hard when my tail wants to wag.":L"演一只很酷的大狗，难在尾巴总想摇。";
	case 1170:return en?L"Admission to my little show is one soft woof.":L"这场小演出，门票是一声轻轻的汪。";
	case 1183:return en?L"One happy head tilt from your desk pup.":L"桌边的小狗向你发来一个乖巧的歪头。";
	case 1190:return en?L"Nothing needed from me just now. Being a pup suits me.":L"这会儿不需要我做什么，当只小狗就挺好。";
	case 1192:return en?L"Can I leave a tiny paw mark on this corner?":L"这一页的角角，借我按个小爪印。";
	case 1196:return en?L"Paper gets folded corners. This screen gets puppy ears.":L"纸书爱折角，屏幕就交给我的小狗耳。";
	case 1199:return en?L"Perfect stop! Your puppy bookmark just learned to brake.":L"停得正好，小狗书签刚学会刹车。";
	case 1200:return en?L"Your very own bookmark wags its tail. Can the others do that?":L"你的专属书签会摇尾巴，别的书签会吗？";
	case 1205:return en?L"The wheel spins circles. My ears bounce along.":L"滚轮转圈圈，我的耳朵跟着一晃一晃。";
	case 1209:return en?L"A soft plush cover would make that wheel extra cozy.":L"想给滚轮套个小毛圈，转起来肯定很软。";
	case 1213:return en?L"It's like a long leash. Every scroll lets out more!":L"我差点把页面当牵引绳，越放越长。";
	case 1214:return en?L"Left paw for pages, right paw to steady the pup.":L"左爪负责翻页，右爪负责稳住小狗。";
	case 1216:return en?L"The wheel taught my paw the gentlest flick.":L"我的爪垫跟着滚轮练会了轻轻一拨。";
	case 1227:return en?L"I was practicing my puppy tracking shot.":L"刚才我练的是小狗专用跟拍镜头。";
	case 1234:return en?L"I'd trim the page edges with a little fluffy fringe.":L"翻到这儿，我想给书边镶一圈绒毛边。";
	case 1240:return en?L"Flowers in paper books, a little pup in digital ones.":L"纸书里夹着花，电子书里住着小狗。";
	case 1241:return en?L"Page train arriving. Please take your pup with you!":L"叮咚，翻页小列车到站，请带好随身小狗。";
	case 1253:return en?L"A little frisbee just sailed across my imagination.":L"刚才有一只飞盘从我的想象里划过去了。";
	case 1254:return en?L"The water's still enough to reflect a pup now.":L"这一弯水面静下来，能照见小狗啦。";
	case 1259:return en?L"That looked like a waterfall. My fur stayed dry!":L"刚才这段看着像瀑布，幸好狗毛没湿。";
	case 1262:return en?L"I'll plant a little flag with a bone on it here.":L"我在这儿插面小旗，旗上画着小骨头。";
	case 1264:return en?L"Did that hill we passed look like a sleepy pup?":L"刚翻过的那座山，像不像一只趴着的小狗？";
	case 1265:return en?L"Little paws marching along—I didn't miss a step.":L"我迈开小短腿跟着走，一步没落下。";
	case 1267:return en?L"I'm calling this long route the Paw Print Trail.":L"我给这条长长的路取名叫爪印小径。";
	case 1272:return en?L"A very brave pup was riding the crest of that wave.":L"刚才浪尖上坐着一只很勇敢的小狗。";
	case 1277:return en?L"I had my frisbee ready before we reached shore.":L"靠岸前我已经把飞盘叼在嘴边了。";
	case 1283:return en?L"Ding! Puppy reception on this floor. Right this way.":L"叮，这层是小狗接待处，请往我这边看。";
	case 1287:return en?L"The scroll lift has stopped. One pup stepping out.":L"滚轮电梯停稳了，小狗乘客有序出场。";
	case 1288:return en?L"A sunny lawn on every floor? I'd get off at every stop.":L"要是每层都有小草坪，我就每层都下去看看。";
	case 1289:return en?L"Moving stairs are perfect for short little puppy legs.":L"这里的楼梯会自己走，真适合短腿小狗。";
	case 1293:return en?L"That stop put the brakes on my ears too!":L"这个急停，连我的小狗耳都刹住啦。";
	case 1298:return en?L"And down the course we go, ears flying in the breeze!":L"给这段滑行配个解说，选手耳朵迎风飘扬！";
	case 1300:return en?L"You won that chase by half a nose!":L"这一轮小狗追逐赛，你赢了半个鼻尖。";
	case 1303:return en?L"I'd sew little bone buttons along the way we came.":L"我想在翻过的地方，缝一排骨头小纽扣。";
	case 1304:return en?L"Unroll that and my bed gets a long red carpet.":L"这一卷展开以后，能给狗窝当长地毯。";
	case 1309:return en?L"Let's use that distance to measure a puppy leap.":L"我要拿这段长度来量量小狗能跳多远。";
	case 1314:return en?L"The study room pup has a reserved seat again.":L"自习室里的小狗，今天也有固定座位。";
	case 1317:return en?L"Puppy reading room rule. Tails clear of the text.":L"小狗阅览室有个规矩，尾巴不许挡字。";
	case 1327:return en?L"When the mouse turns, my nose makes way.":L"小鼠标一转身，我的鼻尖就给它让路。";
	case 1332:return en?L"Cut! Can the pup in the background turn around now?":L"导演喊停啦，路过的小狗可以回头了吗？";
	case 1337:return en?L"I'd call this scene “The Pup Who Chased a Page.”":L"这一幕该叫《小狗追着页面跑》。";
	case 1338:return en?L"Things moved fast. This pup extra almost missed the mark.":L"刚才画面切得快，群演小狗差点站错位。";
	case 1340:return en?L"Would my ears flop back if we played it in reverse?":L"我想把这段倒过来放，看耳朵会不会飘回去。";
	case 1341:return en?L"Circle this spot and we'll have Puppy Island on the map.":L"咱们在这儿画个圈，地图上就有小狗岛啦。";
	case 1343:return en?L"My compass points up, then tries to point at treats.":L"我的方向针一会儿指上，一会儿想指零食。";
	case 1345:return en?L"I used little bones as signposts at the forks.":L"一路上的小岔口，我都用小骨头当路标。";
	case 1347:return en?L"Time to add a paw-shaped landmark to the map.":L"翻到这儿，地图上该添个爪印地标了。";
	case 1352:return en?L"That scrolling rhythm calls for a puppy wiggle dance.":L"这段滑行的节奏，刚好配一支小狗摇摆舞。";
	case 1358:return en?L"I've got that rhythm tucked under my paw pads.":L"我把刚才的节奏踩在了爪垫下面。";
	case 1359:return en?L"That page-turning tune ends on a tiny woof.":L"这次翻页曲的尾音，就用一声短短的汪。";
	case 1363:return en?L"Does the new seat come with dog biscuits too?":L"请问新座位也包小饼干吗？";
	case 1365:return en?L"Am I any closer to a raise in treats over here?":L"搬到这边以后，我离升职加肉干还远吗？";
	case 1368:return en?L"This office chair feels tailor-made for a pup.":L"这里的办公椅，好像是按小狗身形定做的。";
	case 1370:return en?L"A new desk calls for a fresh shake of fluff.":L"换了工位，绒毛也得重新抖一遍啦。";
	case 1376:return en?L"Nice and level. A bowl of dog food wouldn't spill here.":L"这儿挺平的，放一碗狗粮都不会洒。";
	case 1378:return en?L"Time for my most compact sit-stay pose.":L"我在这儿摆个最省地方的乖巧坐姿。";
	case 1380:return en?L"I circled my new spot twice. Just the right softness.":L"我给新垫子转了两圈，软硬刚好。";
	case 1383:return en?L"The breeze turned my ears into two little flags!":L"刚才的风把我耳朵吹得像两面小旗子。";
	case 1384:return en?L"I tied a little bone ribbon to our ride.":L"我给刚才的顺风车系了条骨头形的飘带。";
	case 1388:return en?L"I'd recommend that route to the puppy travel agency.":L"刚才那条路线，我想推荐给狗狗旅行社。";
	case 1390:return en?L"Who else gets to move house by mouse spaceship?":L"坐鼠标飞船搬家，谁家小狗这么酷？";
	case 1391:return en?L"Four paws down. A successful puppy flight!":L"四爪着陆，小狗飞行圆满成功！";
	case 1392:return en?L"Spot-on landing, right on my paw pads!":L"着陆点选得好，正中我的小爪垫。";
	case 1401:return en?L"A little empty here. Let's start with an imaginary bed.":L"新家有点空，先放张想象中的软垫。";
	case 1405:return en?L"One woof ought to do for a doorbell.":L"新窝的门铃就用一声汪吧。";
	case 1408:return en?L"We need a little shelf here for puppy comics.":L"这里缺个小书架，专门摆狗狗漫画。";
	case 1409:return en?L"May I roll out a patch of lawn along the new doorstep?":L"可以在新家门口铺一块小草坪吗？";
	case 1410:return en?L"I fancy turning this place into a tiny puppy cafe.":L"我想把这里布置成一间小狗咖啡馆。";
	case 1421:return en?L"Hello, neighbors! I'm a friendly little pup.":L"新邻居们好，我是一只好相处的小狗。";
	case 1424:return en?L"Housewarming lawn party! You're my only guest.":L"刚搬来就想办个草坪派对，邀请你一个。";
	case 1426:return en?L"A hello gift from the new pup on the block. Woof!":L"新来的小狗给大家带了点见面礼，汪～";
	case 1427:return en?L"Any little shops selling dog treats on this street?":L"这条街上有没有卖磨牙棒的小店呀？";
	case 1428:return en?L"Trying the local accent. Is this how you woof here?":L"我来学学本地口音，汪是这样叫的吗？";
	case 1430:return en?L"Need a guard pup around here? I live close by!":L"这边要招看门小狗吗？我正好住得近。";
	case 1437:return en?L"A paw print this way points to my little home.":L"爪印朝这边摆，就是小狗家的小箭头。";
	case 1439:return en?L"Better plant my paws steady around these edges.":L"我得在这儿站稳脚跟，免得滑到边边。";
	case 1441:return en?L"New address. By your side, care of the pup.":L"新地址写好啦，主人手边，小狗收。";
	case 1442:return en?L"Send all future treats to this address, please.":L"以后寄小肉干，记得寄到这边来哦。";
	case 1444:return en?L"I name this place Number One, Bark Lane.":L"我给这里取名叫「汪汪巷一号」。";
	case 1445:return en?L"I'll leave a note at the old place for my tennis ball.":L"老地方留张小纸条，告诉小网球我搬啦。";
	case 1447:return en?L"This time I'd like a mailbox big enough for a pup.":L"这回的收件箱，要选能装下整只小狗的。";
	case 1448:return en?L"A new puppy pin on the map, right here!":L"地图上多了个小狗坐标，就是这里。";
	case 1452:return en?L"A round rug here would fit me curled up perfectly.":L"这边铺块圆地毯，趴上去就刚好填满。";
	case 1453:return en?L"A little wooden sign could be our new welcome flag.":L"要不立块小木牌给新家当欢迎旗？";
	case 1456:return en?L"A decorating budget of one treat bone? I can do it.":L"装修预算一根小骨头，我也能搞定。";
	case 1458:return en?L"A “Pup inside” sign will help you find me here.":L"贴个「内有小狗」的牌子，省得你找我。";
	case 1462:return en?L"Any armrests here? My chin would like one.":L"这把椅子有扶手吗？下巴想搭一下。";
	case 1466:return en?L"One problem with this seat. I melt into a pancake!":L"新座位有个小问题，太容易摊成狗饼啦。";
	case 1469:return en?L"I'll try this seat. Can I pay rent in tail wags?":L"这个座位我先试用，租金可以用摇尾巴付吗？";
	case 1470:return en?L"A dog knows the right seat when it finds one.":L"小狗选座讲究缘分，这回对上啦。";
	case 1471:return en?L"Prize machine? You just won a real puppy!":L"刚才是抓娃娃吗？恭喜你抓到一只真小狗！";
	case 1473:return en?L"You move, I move. A little game of puppy chess!":L"你挪一步，我走一步，像不像下小狗棋？";
	case 1474:return en?L"Like a jigsaw piece, I clicked right into place.":L"刚才像拼图，咔哒一下，小狗归位。";
	case 1476:return en?L"A new starting line? Ready, set, go!":L"这边是新的起跑线吗？我先蹲稳准备起跑。";
	case 1481:return en?L"First sniff of new territory. Any biscuit scent?":L"新领地第一件事，闻闻有没有饼干味儿。";
	case 1482:return en?L"Expedition complete. The entire crew is one pup.":L"探险队到达目的地，全员一只小狗。";
	case 1488:return en?L"Ears perked up to check the breeze at this stop.":L"第一次站在这儿，先竖起耳朵探探风向。";
	case 1499:return en?L"You found me a spot. You get half of my favorite cushion!":L"有你帮我找地方，最喜欢的软垫也分你一半。";
	default:return fallback;
	}
}
}
