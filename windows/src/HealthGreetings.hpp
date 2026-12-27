#pragma once

#include <windows.h>
#include "DogCopy.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <numeric>
#include <random>

namespace paw::health {

// Alert kinds 2..4. Translations share an index even when the UI language changes.
struct Phrase { const wchar_t *zh, *en; };

// Intentional line breaks keep short phrases together at desktop-pet sizes.
inline constexpr Phrase water[]{
    {L"要不要喝一口水？", L"Fancy a sip of water?"},
    {L"慢慢喝点水，不着急。", L"Sip some water.\nTake your time."},
    {L"腾只手出来，\n喝点水吧。", L"Free up a hand\nfor a sip of water."},
    {L"手边有水吗？\n喝一口吧。", L"Water handy? Have a sip."},
    {L"温的凉的都好，\n喝口水？", L"Warm or cool, how\nabout some water?"},
    {L"喝水歇一会儿，\n再接着忙。", L"A sip of water,\nthen back to it."},
    {L"小口小口地喝点水吧。", L"Try a few little\nsips of water."},
    {L"有空抿一口水就好。", L"Sip some water\nwhen you can."},
    {L"忙里偷闲，喝两口水？", L"Got a moment\nfor some water?"},
    {L"喝口水，润润嗓子吧。", L"A sip of water\nfor your throat?"},
    {L"喵，陪我喝点水吧。", L"Meow. Join me\nfor some water?"},
    {L"你喝水，我守键盘。", L"You sip water.\nI'll guard the keys."},
    {L"我举爪，你举杯喝水。", L"Paw up! Cup up!\nSip some water."},
    {L"小猫请你喝口水。", L"A sip of water,\ncourtesy of the cat."},
    {L"喝口水，\n听我打个呼噜。", L"Sip some water\nwhile I purr."},
    {L"你用杯子我用碗，\n一起喝水。", L"Your cup, my bowl.\nLet's sip water."},
    {L"你喝水的工夫，\n我数数胡子。", L"Sip water while I\ncount my whiskers."},
    {L"摸猫之前，先喝口水？", L"Sip some water\nbefore you pet me?"},
    {L"你喝口水，我眨个眼。", L"You sip water, I'll blink."},
    {L"端杯喝水吧，\n要猫爪帮忙吗？", L"Have some water.\nNeed a paw?"},
    {L"插句话，\n记得喝口水呀。", L"Just chiming in.\nHave some water."},
    {L"敲个句号，抿一口水。", L"Type a period,\ntake a sip of water."},
    {L"敲完这行，喝口水吧。", L"Finish this line,\nthen sip water."},
    {L"翻页时，记得喝点水。", L"New page? Have\na sip of water."},
    {L"点完保存，\n顺手喝口水。", L"Hit save, then\nsip some water."},
    {L"等加载的空当，\n喝点水？", L"Waiting for it\nto load? Sip water."},
    {L"回消息前，\n先抿一口水。", L"Sip some water\nbefore you reply."},
    {L"下一件事之前，\n喝口水。", L"A sip of water\nbefore the next task."},
    {L"切换窗口时\n也能喝口水。", L"New window?\nSip some water."},
    {L"水杯在等你呢，\n喝一口吧。", L"Water is waiting.\nHave a sip."},
    {L"轮到白开水啦，\n喝一口？", L"Plain water gets\na turn. A sip?"},
    {L"来，喝口水，\n尝尝清甜。", L"Sip some water.\nA hint of sweetness?"},
    {L"喝口水，听听咕嘟声。", L"Sip some water.\nHear that gulp?"},
    {L"喝口水，\n给这杯水打几分？", L"Sip some water.\nWhat's your verdict?"},
    {L"喝一小口水，凉不凉？", L"Try a sip of water.\nIs it cool?"},
    {L"喜欢温热的？\n喝点温水吧。", L"Like it warm?\nTry warm water."},
    {L"喝口清水，换换口味。", L"Sip plain water\nfor a change."},
    {L"来点清爽的，\n喝口水吧。", L"A refreshing sip of water?"},
    {L"嘴唇有点干？\n喝口水吧。", L"Lips a little dry?\nSip some water."},
    {L"哪怕只喝\n一小口水也好。", L"Even a tiny sip\nof water counts."},
    {L"杯子空了？\n续点水喝吧。", L"Cup empty? Refill\nwith water and sip."},
    {L"水杯挪近点，\n喝口水吧。", L"Bring your water\ncloser for a sip."},
    {L"拧开瓶盖，喝一口水。", L"Twist the cap off\nand sip some water."},
    {L"有吸管的话，\n吸一口水？", L"Got a straw?\nSip some water."},
    {L"捧着杯子，\n慢慢喝点水。", L"Cup in both hands,\nsip some water."},
    {L"喝口水，\n杯子放稳再忙。", L"Sip water. Set\nthe cup down safely."},
    {L"水烫就等凉一点再喝。", L"Hot water? Let it\ncool before a sip."},
    {L"杯底还有点水？\n喝一口吧。", L"A little water left?\nTake a sip."},
    {L"给杯垫放个假，\n喝口水。", L"Sip water. Give\nthe coaster a break."},
    {L"挑个喜欢的杯子\n喝点水。", L"Sip water from\nyour favorite cup."},
    {L"咱俩一起喝水，\n我先来！", L"Water break?\nI'll sip first!"},
    {L"喝水碰个杯？\n我用小碗。", L"A toast with water?\nI'll use my bowl."},
    {L"喝口水吧，\n我保证不碰杯子。", L"Sip water. I won't\ntouch your cup."},
    {L"你安心喝水，\n鼠标归我看。", L"Sip water. I'll\nwatch the mouse."},
    {L"喝水比赛，\n比谁喝得慢。", L"Water race!\nSlowest sip wins."},
    {L"喝口水，\n别沾湿猫胡子。", L"Sip water.\nMind the whiskers!"},
    {L"我舔舔爪子，\n你喝点水。", L"I'll lick my paw.\nYou sip water."},
    {L"听见喵了吗？\n是请你喝水。", L"That meow means\nhave some water."},
    {L"你喝口水，\n我给你让个位。", L"I'll scoot over.\nHave some water."},
    {L"猫爪够不着，\n替我喝口水？", L"Can't reach. Sip\nsome water for me?"},
    {L"今日特饮是水，\n来一口？", L"Water's the house\nspecial. A sip?"},
    {L"一杯白开水，\n请慢慢喝。", L"Plain water for you.\nSip and enjoy."},
    {L"喝口水，\n敬认真做事的你。", L"A sip of water\nto your hard work!"},
    {L"喝口水，\n庆祝一点小进展。", L"To small wins!\nSip some water."},
    {L"想许个愿吗？\n喝口水再许。", L"Making a wish?\nSip some water first."},
    {L"有请水杯上场，\n喝口水吧。", L"Cue the cup.\nTime for water!"},
    {L"喝口水，\n我给你鼓个掌。", L"Sip some water.\nI'll clap."},
    {L"喝口温水，\n顺便暖暖手。", L"Sip warm water.\nWarm your hands."},
    {L"不必干杯，\n抿口水就好。", L"No need to chug.\nJust sip some water."},
    {L"喝口水吧，\n这回我请客。", L"Have some water.\nIt's on me."},
    {L"想事情时\n也能慢慢喝水。", L"Sip some water\nwhile you think."},
    {L"找灵感的路上，\n先喝口水。", L"Need an idea?\nTry some water."},
    {L"在想怎么措辞？\n抿口水吧。", L"Hunting for a word?\nSip some water."},
    {L"做决定前，\n喝口水也好。", L"A sip of water\nbefore you decide?"},
    {L"有个好点子？\n喝口水庆祝。", L"Great idea? Toast\nit with some water."},
    {L"开口前，\n先喝水润润喉。", L"Sip some water\nbefore you speak."},
    {L"读到这里，\n正好喝口水。", L"Made it this far?\nSip some water."},
    {L"喝水时，\n思路也可以放个假。", L"Sip water and let\nyour mind wander."},
    {L"接下来做什么？\n先喝口水。", L"What's next?\nA sip of water."},
    {L"有点口渴吗？\n喝几口水吧。", L"A bit thirsty?\nSip some water."},
    {L"喝口水，\n享受片刻清静。", L"Enjoy a quiet\nsip of water."},
    {L"等回复时，\n正好喝口水。", L"Waiting on mail?\nHave some water."},
    {L"喝几口水，你说了算。", L"How many sips of\nwater? Your call."},
    {L"一杯水可以分几次喝。", L"Sip your water\na little at a time."},
    {L"喝口水？\n刚喝过就算啦。", L"Sip some water?\nSkip if you just did."},
    {L"不方便的话，\n晚点再喝水。", L"Hands full? Sip\nsome water later."},
    {L"陪你安静喝口水，\n我不喵。", L"Quiet sip of water?\nNo meows from me."},
    {L"小猫点了杯水，\n分你一口。", L"I ordered water.\nWant a sip?"},
    {L"给忙碌加个逗号，\n喝口水。", L"Pause for a little\nsip of water."},
    {L"喝口水，\n听听窗外的声音。", L"Sip water.\nListen outside."},
    {L"小猫探头，\n只想请你喝水。", L"Kitty popping in.\nHave some water."},
    {L"喝口水吧，\n尾巴给你打拍子。", L"Sip water. My tail\nkeeps the beat."},
    {L"你喝水，\n我练习安静坐好。", L"Sip water. I'll\ntry to sit still."},
    {L"喝口水，\n给小猫做个示范。", L"Show kitty how\nto sip water."},
    {L"我来报幕，\n下一项是喝水。", L"And now, a sip of water!"},
    {L"悄悄说一句，\n喝点水吧。", L"Psst. Have a little water."},
    {L"喝口水，\n再去找我玩吧。", L"Have some water\nbefore we play."},
    {L"今天也请好好喝水呀。", L"Remember to sip\nsome water today."},
    {L"这杯水的第一口，\n慢慢喝。", L"Savor that first\nsip of water."},
    {L"我抖抖耳朵，\n你喝口水。", L"I'll twitch my ears.\nYou sip water."},
};

inline constexpr Phrase stretch[]{
    {L"起来站一小会儿吧。", L"Stand up for a\nlittle break."},
    {L"站起来，\n换个高度看世界。", L"Stand for a\nnew perspective."},
    {L"椅子想休假，\n起来走走？", L"Give your chair\na break. Walk a bit?"},
    {L"我守着桌子，\n你去走走。", L"I'll mind the desk.\nTake a walk."},
    {L"方便的话，\n起来活动一下。", L"Move around if\nyou have a moment."},
    {L"站起来听听\n周围的声音吧。", L"Stand up and listen\nfor a moment."},
    {L"下一句话，站着想想？", L"Stand up to plan\nyour next line?"},
    {L"想事儿时\n也能踱踱步呀。", L"Try pacing\nwhile you think."},
    {L"起来看看窗外有什么？", L"Stand up and peek outside?"},
    {L"给腿脚放个风，\n去走走。", L"Let your legs\nout for a stroll."},
    {L"不走远，站起来就好。", L"Just standing\nup is plenty."},
    {L"站起来看，\n我是不是更小了？", L"Stand up. Do I\nlook even tinier?"},
    {L"站起来找找\n最远的那抹绿。", L"Stand up and spot\nsome distant green."},
    {L"下一次深呼吸，\n站着来？", L"Stand up for your\nnext deep breath?"},
    {L"起来站站，\n双手歇一歇。", L"Stand up and rest\nyour hands."},
    {L"站起来，\n慢慢数几声喵。", L"Stand and count\na few slow meows."},
    {L"给自己留个\n起身的空当吧。", L"Take a moment to stand up."},
    {L"站着发会儿呆也挺好。", L"Stand up and let\nyour mind wander."},
    {L"小猫提议，起立休息。", L"This cat votes for\na standing break."},
    {L"起身去透透气，\n换换心情。", L"Step out for\nsome fresh air."},
    {L"去门口溜达一趟？", L"Fancy a stroll\nto the door?"},
    {L"起来走个小圈儿吧。", L"Get up and take\na little lap."},
    {L"慢慢走，试试猫步。", L"Try a slow,\ncatlike stroll."},
    {L"走几步，\n听听自己的脚步声。", L"Walk a bit. Listen\nto your footsteps."},
    {L"陪我巡视一下\n桌子周围？", L"Patrol the desk\nwith me? Walk a lap."},
    {L"去窗边走走，\n看看天色。", L"Window stroll?\nCheck the sky."},
    {L"走到有光的地方去吧。", L"Walk over to a\npatch of light."},
    {L"在座位旁走两步也行。", L"A few steps by\nyour chair count."},
    {L"起来逛逛，\n挑条新路线。", L"Get up and walk\na different route."},
    {L"走一走，别急着折返。", L"Take a walk.\nNo rush to turn back."},
    {L"去看看走廊那头\n有什么？", L"Walk to the end\nof the hall?"},
    {L"走几步，\n看窗外是晴是阴？", L"Take a stroll.\nSun or clouds today?"},
    {L"慢悠悠散个步，\n不用数步数。", L"Stroll a bit.\nNo counting steps."},
    {L"带着灵感去散个步吧。", L"Take your ideas\nfor a stroll."},
    {L"想不想边走\n边哼个调子？", L"How about a walk\nand a little hum?"},
    {L"溜达到你喜欢的\n角落吧。", L"Stroll over to\nyour favorite spot."},
    {L"跟着心里的节拍\n走两步。", L"Take a few steps\nto your own beat."},
    {L"散步不用有目的地呀。", L"Go for a walk with\nno destination."},
    {L"起身去找找\n最安静的地方。", L"Get up and find\na quiet spot."},
    {L"走一小段，\n回来再继续。", L"Take a short walk,\nthen carry on."},
    {L"伸个懒腰，\n像猫刚睡醒那样。", L"Stretch like\na cat waking up."},
    {L"松开鼠标，\n展开双臂吧。", L"Mouse down.\nArms out wide."},
    {L"手臂伸一伸，\n够够云朵？", L"Stretch your arms\ntoward the clouds?"},
    {L"起身抖抖手，\n放松一下。", L"Stand and shake\nout your hands."},
    {L"起身活动一下脚踝吧。", L"Stand up and move\nyour ankles a bit."},
    {L"站一会儿，\n肩膀放松点。", L"Stand a bit. Let\nyour shoulders rest."},
    {L"站起来，\n让胳膊自然摆摆。", L"Stand and let\nyour arms swing."},
    {L"伸伸腿，\n小心别踢到桌子。", L"Stretch your legs.\nMind the desk!"},
    {L"起身伸个懒腰，\n手指也张开。", L"Stand, stretch and\nspread your fingers."},
    {L"耸耸肩，\n再轻轻放下来。", L"Shrug, then let\nyour shoulders drop."},
    {L"站起来，\n脚尖轻轻打个拍子？", L"Stand and tap\na toe to the beat?"},
    {L"伸个懒腰，\n大大方方的。", L"Go ahead, take\na nice big stretch."},
    {L"起来轻轻晃晃，\n像棵小树。", L"Stand and sway\nlike a little tree."},
    {L"站起来，\n舒舒服服伸展一下。", L"Stand up for a\ncomfy stretch."},
    {L"站站吧，\n手腕也歇一歇。", L"Stand and give\nyour wrists a break."},
    {L"想换换脑子？\n起来走两步。", L"Clear your head\nwith a short walk?"},
    {L"脚步轻一点，\n陪我溜一圈？", L"Quiet paws.\nA little walk with me?"},
    {L"站起来，\n轻轻伸展双臂吧。", L"Get up. Give your\narms a stretch."},
    {L"椅子往后挪挪，\n起来伸伸腿。", L"Chair back.\nStand and stretch."},
    {L"小小伸个懒腰也算数。", L"Even a tiny\nstretch counts."},
    {L"散步回来，\n我还在这儿。", L"Take a stroll.\nI'll be here."},
    {L"你起来走，\n我负责数脚印。", L"You walk, I'll count\nthe paw prints."},
    {L"站起来，\n让我看看谁更高。", L"Stand up. Let's\nsee who's taller."},
    {L"起身走走，\n尾巴我来摇。", L"You walk. I'll\nswish my tail."},
    {L"陪小猫做个伸展操？", L"Join a cat for a\nlittle stretch?"},
    {L"键盘借我趴会儿，\n你去活动下。", L"Go move a bit.\nI call the keyboard."},
    {L"起身找个适合\n猫睡觉的地方？", L"Go scout a spot\nfor a catnap?"},
    {L"伸个懒腰，喵声可选。", L"Have a stretch.\nMeow optional."},
    {L"站起来，\n看看能不能摸到云？", L"Stand up. Can you\nreach the clouds?"},
    {L"起身走走，\n顺便找找猫毛。", L"Go for a walk.\nSpot any cat hair?"},
    {L"起来伸展一下\n想象中的尾巴。", L"Stand and stretch\nan imaginary tail."},
    {L"小猫发来一张\n散步邀请函。", L"You're invited on\na kitty stroll."},
    {L"站起来跟我\n挥挥爪子吧。", L"Stand up and wave\na paw at me."},
    {L"伸伸爪子，\n给我个隔空击掌。", L"Stretch a paw out\nfor an air five."},
    {L"站起来看看，\n影子也跟着动吗？", L"Stand up. Did your\nshadow move too?"},
    {L"起身踩几步，\n地板归你啦。", L"Take a few steps.\nThe floor is yours."},
    {L"你走一步，\n抵得上我几步呀？", L"One step for you,\nhow many for me?"},
    {L"起身走走，\n座位我给你占着。", L"Take a stroll.\nI'll save your seat."},
    {L"伸个懒腰，\n顺便打个哈欠？", L"Pair a stretch\nwith a yawn?"},
    {L"人类也有\n伸懒腰的特权哦。", L"Humans get to\nstretch, too."},
    {L"手头能停的话，\n走走吧。", L"Free to pause?\nTake a little walk."},
    {L"给这段工作收个尾，\n伸伸腰。", L"Wrap up this bit\nwith a stretch."},
    {L"等加载的时候，\n起来站站？", L"If it's loading,\nstand for a bit?"},
    {L"趁着换任务，\n起身走两步。", L"Between tasks?\nGet up and walk."},
    {L"读下一行前，\n先伸伸腰？", L"Stretch before\nthe next line?"},
    {L"起身去把东西\n放回原位？", L"Stand up and put\nsomething away?"},
    {L"没思路时，\n不妨起来动动。", L"Out of ideas? Get\nup and move a bit."},
    {L"下一首歌，\n站着听如何？", L"Stand up for\nthe next song?"},
    {L"想歇会儿，\n就起身看看远处。", L"Stand up and look\ninto the distance."},
    {L"翻页前，\n先活动活动手脚。", L"Move a bit before\nthe next page."},
    {L"站起来，\n顺手理理衣角。", L"Stand up.\nSmooth your shirt."},
    {L"起身走走，\n看看附近的绿植？", L"Walk over to\ncheck on a plant?"},
    {L"眼睛离屏，身体离椅。", L"Screen break.\nUp you get!"},
    {L"起身松松肩，\n再慢慢坐下。", L"Stand and relax\nyour shoulders."},
    {L"起身走走，\n想件开心的小事。", L"Walk a bit. Think\nof something nice."},
    {L"起身伸个腰，\n动作慢一点。", L"Stand up for a nice\nslow stretch."},
    {L"去走走吧，\n我替你守着光标。", L"Take a walk. I'll\nwatch the cursor."},
    {L"起身走走，\n听听有没有鸟叫。", L"Go for a walk.\nListen for birds."},
    {L"伸个懒腰，\n再选下一件事。", L"Stretch, then\npick what's next."},
    {L"今天想往哪儿走走？", L"Which way shall\nwe stroll today?"},
};

inline constexpr Phrase both[]{
    {L"跟猫伸个懒腰，\n再喝口水。", L"Stretch like a cat,\nthen sip water."},
    {L"我看键盘，\n你起身喝口水。", L"I'll mind the keys.\nStand and sip."},
    {L"喵，起来陪我走两步，\n喝点水？", L"Meow! A little\nwalk and a sip?"},
    {L"我伸爪，你伸腰，\n别忘喝水。", L"Stretch with me,\npaws up! Then sip."},
    {L"给猫腾个座，\n站着喝口水吧。", L"My turn to sit!\nStand and sip."},
    {L"猫咪带操，\n伸懒腰，喝口水。", L"Cat-led break!\nStretch and sip."},
    {L"我来打个滚，\n你起来喝点水？", L"I'll roll over.\nYou stand and sip?"},
    {L"陪小猫走走，\n回来喝水。", L"Walk with me. Sip\nwhen you're back."},
    {L"先伸腰喝口水，\n再跟我击掌！", L"Stretch, sip, then\nhigh-five my paw!"},
    {L"猫式休息，\n慢慢伸展，小口喝水。", L"Cat break. Slow\nstretch, small sips."},
    {L"椅子也歇会儿，\n起来喝口水。", L"Let the chair rest.\nStand and sip."},
    {L"鼠标放个假，\n走走喝点水。", L"Mouse break! Take\na walk and a sip."},
    {L"手离键盘，\n伸个懒腰再喝水。", L"Keys can wait.\nStretch and sip."},
    {L"这行写完，\n起身喝点水吧。", L"After this line,\nstand up and sip."},
    {L"让屏幕歇歇，\n去走走喝水。", L"Screen break!\nWalk and sip."},
    {L"换个办公姿势，\n站起来喝口水。", L"Change it up.\nStand and sip water."},
    {L"翻页前，\n伸伸胳膊喝口水。", L"Stretch and sip\nbefore the next page."},
    {L"走去茶水间喝口水？", L"Walk to the break\nroom for water?"},
    {L"保存一下，\n起来走走喝口水。", L"Save your work.\nTake a walk and sip."},
    {L"下一件事之前，\n起身喝点水。", L"Next task?\nStand and sip first."},
    {L"先喝口水，\n再去溜达一圈。", L"Sip some water,\nthen take a stroll."},
    {L"喝两口水，\n再起来伸伸腿。", L"A few sips, then\nstretch your legs."},
    {L"喝水啦，\n顺便站起来看看远处。", L"Sip, stand and look\ninto the distance."},
    {L"喝口水，\n放下杯子伸个懒腰。", L"Sip. Cup down.\nBig stretch!"},
    {L"喝点水，\n起来给肩膀松松绑。", L"Stand and sip.\nRelax shoulders."},
    {L"喝口水，\n站起来看看我多小？", L"Sip and stand.\nHow tiny do I look?"},
    {L"喝口水，\n站起来掸掸猫毛。", L"Sip, stand,\nbrush off fur."},
    {L"喝完这口水，\n陪我踱两步？", L"A sip of water,\nthen a walk with me?"},
    {L"喝口水再起身，\n慢慢来。", L"Sip, then stand up.\nTake your time."},
    {L"抿口水，\n往天花板伸伸手。", L"Sip, then stretch\nup to the ceiling."},
    {L"走到窗边，\n喝口水看看天。", L"Walk over.\nA sip by the window."},
    {L"绕桌走一圈，\n再喝口水庆祝。", L"Desk lap, then\na victory sip!"},
    {L"走到水杯那儿，\n记得喝一口。", L"Walk to your cup\nand take a sip."},
    {L"走到门口再回来，\n喝点水吧。", L"Walk to the door\nand back, then sip."},
    {L"走去喝口水，\n回来绕个小弯。", L"Walk for a sip.\nStroll on back."},
    {L"试试猫步？\n走一圈再喝水。", L"Try a catwalk,\nthen sip some water."},
    {L"原地踏几步，\n再喝口水如何？", L"March in place,\nthen have a sip?"},
    {L"走走喝口水，\n顺路看看绿植。", L"Walk and sip.\nCheck a plant."},
    {L"走到阳光底下，\n喝口水吧。", L"Walk to a sunny\nspot for a sip."},
    {L"走去喝口水，\n顺便找找我的影子。", L"Walk for a sip.\nSpot my shadow?"},
    {L"伸个大懒腰，\n喝一小口水。", L"Big stretch,\nlittle sip of water."},
    {L"双手举高伸一伸，\n再喝口水。", L"Reach up high,\nthen sip water."},
    {L"往两边伸伸腰，\n再喝点水。", L"Stretch to each\nside, then sip."},
    {L"伸伸腿，\n喝口水，挺惬意。", L"Stretch your legs.\nEnjoy a sip."},
    {L"肩背舒展开，\n慢慢喝口水。", L"Stretch your back.\nSip slowly."},
    {L"双臂打开伸个懒腰，\n再喝水。", L"Stretch your arms\nwide, then sip."},
    {L"打个哈欠也行，\n伸伸腰喝口水。", L"Yawn if you like.\nStretch and sip."},
    {L"站起来，\n伸伸手腕，喝点水。", L"Stand, stretch\nyour wrists and sip."},
    {L"起身伸个懒腰，\n再喝杯里的水。", L"Stand, stretch and\nsip from your cup."},
    {L"像刚睡醒那样伸伸腰，\n喝口水。", L"Stretch like you\njust woke up. Sip!"},
    {L"一起散个小步，\n回来喝口水？", L"A stroll together,\nthen a sip?"},
    {L"站起来喝点水，\n顺序你定。", L"Stand and sip,\nin either order."},
    {L"站起来喝口水，\n跟猫碰个杯。", L"Stand and sip.\nKitty cheers!"},
    {L"喝口水，\n起身慢慢舒展一下。", L"Sip, stand and\nstretch slowly."},
    {L"喝口水，\n起来踮踮脚尖。", L"Sip, stand and rise\nonto your toes."},
    {L"两件小事，\n伸个腰，喝口水。", L"Two little things.\nStretch and sip."},
    {L"散步配一口水，\n来一份吗？", L"A walk with a sip\non the side?"},
    {L"趁喝水站一会儿，\n一举两得。", L"Stand as you sip.\nTwo in one!"},
    {L"喝口水，\n也让双脚出去逛逛。", L"Take a sip and\na little stroll."},
    {L"选个顺序，\n先伸腰还是先喝水？", L"Stretch and sip.\nWhich comes first?"},
    {L"休息键在哪？\n站起来喝口水。", L"Pause button?\nStand and sip water."},
    {L"起身喝口水，\n回来再排日程。", L"Stand and sip.\nPlan the day later."},
    {L"让光标自己闪，\n走走喝口水。", L"Cursor can blink.\nWalk and sip."},
    {L"待办等一等，\n起来喝水吧。", L"Tasks can wait.\nStand and sip water."},
    {L"换个窗口，\n走去窗边喝口水。", L"Switch windows.\nWalk to one and sip."},
    {L"手指歇会儿，\n起身喝口水。", L"Fingers off duty!\nGet up and sip."},
    {L"走几步喝点水，\n回来再敲键盘。", L"Before typing,\nwalk and sip."},
    {L"伸腰喝水这件事，\n猫举双爪赞成。", L"Stretch and sip?\nTwo paws up!"},
    {L"暂停一下，伸伸腰，\n喝水再继续。", L"Pause, stretch,\nsip, then carry on."},
    {L"下个逗号，\n起身喝水的小信号。", L"Next comma? Time\nto stand and sip."},
    {L"走到安静的角落\n喝口水吧。", L"Walk to a quiet\nspot and sip water."},
    {L"起身喝口水，\n听听周围的声音。", L"Stand and sip.\nListen a bit."},
    {L"喝口水，\n起身看看窗外的云。", L"Sip and stand to\nwatch the clouds."},
    {L"站起来喝点水，\n顺手理理衣角。", L"Stand, sip and\nsmooth your shirt."},
    {L"起来倒杯水，\n喝一口再坐。", L"Get up for water.\nSip before sitting."},
    {L"站起来喝口水，\n双手捧杯试试？", L"Stand and sip.\nTry both hands?"},
    {L"不赶路，\n慢慢走几步再喝水。", L"A leisurely walk,\nthen a sip."},
    {L"站起来喝口水，\n想点开心的事。", L"Stand and sip.\nHappy thoughts!"},
    {L"哼着歌走几步，\n停下喝口水。", L"Hum as you walk,\nthen stop for a sip."},
    {L"喝口水，伸展一下，\n做个深呼吸。", L"Sip and stretch.\nBreathe deeply."},
    {L"方便的话，\n起来喝点水吧。", L"When you can,\nstand and sip water."},
    {L"忙完手头这点，\n走走喝口水。", L"When you're done,\nwalk and sip."},
    {L"有空陪我\n站起来喝口水吗？", L"Got time to stand\nand sip with me?"},
    {L"不用走远，\n站起来喝水就好。", L"No need to go far.\nStand and sip."},
    {L"慢慢站起来，\n喝几小口水。", L"Stand up slowly.\nTake a few sips."},
    {L"给自己留点空，\n伸伸腰喝水。", L"Make time for a\nstretch and a sip."},
    {L"要不要站一会儿，\n喝点水？", L"Feel like standing\nup for a sip?"},
    {L"伸伸腿，动动脚趾，\n再喝口水。", L"Stretch, wiggle\nyour toes, then sip."},
    {L"起来走一走，\n喝口水再想。", L"Walk and sip,\nthen mull it over."},
    {L"先起身活动一下，\n再喝点水。", L"Get up and move.\nSip some water."},
    {L"尾巴给你指路，\n走去喝口水。", L"Follow my tail.\nWalk over for a sip."},
    {L"听猫一句，\n站起来喝点水吧。", L"Cat's advice?\nStand and sip water."},
    {L"猫不占你椅子，\n放心起身喝水。", L"I'll save your seat.\nStand and sip!"},
    {L"喝口水，走两步，\n学学猫步？", L"Sip, then try\nwalking like a cat."},
    {L"我数脚步，\n你走几步喝口水。", L"I'll count. Walk\na bit, then sip."},
    {L"伸腰比赛，\n喝口水再开场。", L"Sip first. Then\na stretch contest!"},
    {L"伸个懒腰，\n喝口水，猫给满分！", L"Stretch and sip.\nTen out of ten!"},
    {L"你起身喝水，\n我负责摇尾巴。", L"You stand and sip.\nI'll swish my tail."},
    {L"走几步喝口水，\n回来听我呼噜。", L"Walk and sip.\nCome back for purrs."},
    {L"猫咪发来邀请，\n一起起身喝水？", L"Join me? Let's\nstand up and sip."},
};

inline constexpr size_t count = std::size(water);
static_assert(count == 100 && std::size(stretch) == count && std::size(both) == count);
inline constexpr const Phrase* pools[]{water, stretch, both};

// Persist only the shuffled indices and cursor, never a note or its text.
class Rotation {
    struct Deck {
        std::array<uint8_t, count> order{};
        uint8_t next = count;

        bool valid() const {
            if (next > count) return false;
            std::array<bool, count> seen{};
            for (auto i : order) {
                if (i >= count || seen[i]) return false;
                seen[i] = true;
            }
            return true;
        }
        void shuffle() {
            const auto last = order.back();
            const bool played = order.front() != last;
            LARGE_INTEGER counter{};
            QueryPerformanceCounter(&counter);
            std::minstd_rand rng(counter.LowPart ^ GetTickCount() ^ GetCurrentProcessId());
            std::iota(order.begin(), order.end(), 0);
            std::shuffle(order.begin(), order.end(), rng);
            if (played && order.front() == last)
                std::swap(order.front(), order[std::uniform_int_distribution<int>(1, count - 1)(rng)]);
            next = 0;
        }
    };
    std::array<Deck, std::size(pools)> decks{};
    static constexpr auto key = L"HealthPhraseOrderV1";
    const wchar_t* path = nullptr;
    int offered = 0, visibleKind = 0, visibleLine = 0;

public:
    void load(const wchar_t* registryPath) {
        path = registryPath;
        offered = visibleKind = 0;
        DWORD size = sizeof(decks);
        if (RegGetValueW(HKEY_CURRENT_USER, path, key, RRF_RT_REG_BINARY, nullptr, &decks, &size) != ERROR_SUCCESS
                || size != sizeof(decks)) {
            decks = {};
            return;
        }
        for (auto& d : decks) if (!d.valid()) d = {};
    }

    // Repainting or retrying an interrupted entrance must not advance the deck.
    const wchar_t* peek(int kind, bool english, bool dog=false) {
        if (kind < 2 || kind > 4) return L"";
        auto& d = decks[kind - 2];
        if (d.next == count) d.shuffle();
        offered = visibleKind = kind;
        visibleLine = d.order[d.next];
        return current(kind,english,dog);
    }

    // Delivery advances the deck, but a language change during the hold
    // must translate the card still on screen, not fetch its successor.
    const wchar_t* current(int kind, bool english, bool dog) const {
        if (kind < 2 || kind > 4 || kind != visibleKind) return L"";
        const auto& line = pools[kind - 2][visibleLine];
        const auto fallback=english ? line.en : line.zh;
        return dog?dogcopy::health(100*kind+visibleLine,english,fallback):fallback;
    }

    void delivered(int kind) {
        if (!offered || kind != offered) return;
        ++decks[kind - 2].next;
        offered = 0;
        if (path) RegSetKeyValueW(HKEY_CURRENT_USER, path, key, REG_BINARY, &decks, sizeof(decks));
    }
};
} // namespace paw::health
