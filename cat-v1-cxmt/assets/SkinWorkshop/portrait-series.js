/* Portraits in native workshop coordinates. All washes, markings and guard hairs
 * stay on their own moving part. The standard rig supplies lids and pupils. MIT. */
window.KuroPortraitSeries = function (brushes) {
  'use strict';
  const {both,fur,plushEar,eye,pawClefts,muzzle,eyeSpectacles}=brushes;
  function mirror(b,draw) {
    both(s=>{b.flip(s); draw(s);});
    b.flip(1);
  }
  const pearl='#FFFCF6';
  function portrait(d,index) {
    const [body,leg,paws,tip,shade,lightHair,deepHair]=d.coat;
    const [nose,mouth,whiskers,outline,crease,pad]=d.detail;
    const [headScale,cheekFullness,bodyWidth,neckWidth,earSize,earBaseWidth,
      earPointiness,earSpacing,tailLength,tailThickness,armSpacing,armLength,pawStagger]=d.rig;
    const seed=d.seed ?? (7241+index*109);
    const [bright,dark]=d.faceHair||[lightHair,deepHair];
    return {
      id:d.id,name:d.name,tag:d.tag,flagship:true,
      shape:{build:d.slim?'sleek':'standard',headScale,cheekFullness,bodyWidth,neckWidth,
        earSize,earBaseWidth,earPointiness,earSpacing,tailLength,tailThickness,armSpacing,armLength,pawStagger,...d.posture},
      palette:{body,headBody:d.headBase||body,belly:d.chest||leg,legs:leg,paws,earOuter:d.ears[0],
        earInner:d.ears[3],tail:tip,iris:d.iris[1],pawPads:pad||'#E9AAA1',nose,mouth,whiskers,outline,crease},
      iris(b,s) {
        const colors=s>0 && d.otherEye || d.iris;
        eye(b,colors,s);
      },
      ear(b,s) {
        const [top,mid,base,pinnaDeep,pinnaLight,tuft]=s>0 && d.otherEar || d.ears;
        plushEar(b,{tip:top,mid,base,pinnaDeep,pinnaLight,tuft});
        b.light(tuft+'3A',-12,-40,12,23,.31);
        if(d.earDetail)d.earDetail(b,s);
        if(d.tuft) {
          b.path(tuft+'88','M-31 -21 Q-11 -45 1 -50 L-12 -32 L-3 -37 L-20 -15Z');
          b.path(tuft+'C0','M-28 -19 Q-13 -31 -4 -34 M-23 -22 L-10 -41',.89);
        }
      },
      face(b) {
        d.face(b);
        // Brow hairs sweep up toward the ears. Cheek hair fans outward from
        // the bridge with a softer, shorter nap over the whisker pads.
        fur(b,seed,3450,[-49,-36,98,67],(x,y)=>{
          const ax=Math.abs(x);
          if(Math.hypot(ax-17,y+2)<11.5)return null;
          const dir=y < -7 ? -1.57+.84*Math.tanh(x/17) : Math.atan2(y*.73+4,x);
          if(d.white && d.white(x,y))return [dir,.29,'#FFFFFF','#D3C2B1',d.tuft?1.17:.86];
          if(y>7 && ax<16)return [dir,.2,bright,dark,.69];
          return [dir,y<0?.72:.49,bright,dark,d.tuft?1.15:.9];
        });
        muzzle(b,...d.muzzle);
      },
      body(b) {
        d.body(b);
        b.light(shade+'34',0,-68,35,9,0,.14);
        fur(b,seed+12,2450,[-54,-87,108,101],(x,y)=>{
          const dir=1.57-.58*Math.tanh(x/26);
          const pale=d.bib && Math.abs(x)<d.bib;
          return [dir,pale?.38:.63,pale?pearl:lightHair,pale?'#D5C4B3':deepHair,d.tuft?1.34:.94];
        });
      },
      arm(b,s) {
        d.arm(b,s);
        b.light('#FFF9EC29',61,-4.8,57,5.3);
        fur(b,seed+27+s,370,[14,-12,94,24],x=>
          x>78 && d.bib?[0,.3,pearl,'#C0AA96',.76]:[0,.32,lightHair,deepHair,.89]);
        pawClefts(b.path,d.cleft||crease);
      },
      tail(b) {
        const band=(x,w,c)=>b.path(c,'M'+x+' -13 q7 12 -1 26 h'+w+' q7 -14 0 -26Z');
        d.tail(b,band);
        b.fill(b.ramp(0,-9,0,9,[0,'#FFFEF73D'],[.42,'#FFF8EA00'],[1,shade+'46']));
        fur(b,seed+45,570,[0,-10,112,20],(x,y)=>[y*.016,.52,...(d.tailHair||[lightHair,deepHair]),d.tuft?1.33:1]);
      }
    };
  }

  const first = [
    // Very young cream tabby. Broken apricot pencilling and a soft, pale chin.
    {
      id:'oatbiscuit',name:'奶酥 · 奶油虎斑',tag:'浅杏细纹 · 榛绿瞳',
      rig:[1.155,1.125,1.015,1.075,.91,1.26,.71,1.14,.95,1.34,.96,.89,.38],
      coat:['#EBC195','#F3D7B6','#FFF8EC','#E1A871','#AA6337','#FFF5D8','#B17141'],
      detail:['#D68E83','#885A52','#9C766398','#916C514E','#AF836555'],
      ears:['#C4875E','#EBB986','#F2C994','#D89184','#F7CBBF','#FFF6E5'],
      iris:['#383922','#535D2E','#96A555','#CCCE83','#F9F0B5'],
      muzzle:['#AD776453','#FFFDF6EE',4.3],bib:20,
      face(b) {
        const {fill,light,path,ramp}=b;
        fill(ramp(0,-36,0,31,[0,'#D99C63'],[.37,'#ECC08B'],[.71,'#F8D9AF'],[1,'#FFEFDA']));
        light('#FFE9BB',0,-6,9,23);
        light('#FFFBF0',0,19,32,17,0,.52);
        both(s=>{
          light('#FFF4DD',s*18,-13,12,5,s*.36);
          light('#EEB18598',s*34,7,16,16);
          light('#FFFBEF',s*16,9,16,6,-s*.06,.24);
          light('#F19F893C',s*23,12.6,9,4.2);
        });
        mirror(b,()=>{
          path(ramp(0,-32,0,-8,[0,'#AE6136A6'],[.71,'#BD703777'],[1,'#C0714200']),
            'M2 -38 Q6 -24 2 -10 Q8 -14 9 -24 L8 -20 Q12 -28 8 -38 Z M14 -36 Q18 -25 10 -16 Q22 -21 20 -35 Z M25 -34 Q27 -25 21 -20 L34 -29Z');
          path('#BF743E89','M26 0 Q39 -6 52 -14 L54 -6 Q40 -4 26 1 M28 5 Q42 4 49 0 Q44 7 28 7 M30 12 Q42 9 54 13 Q43 14 30 12');
          path('#FFF5DF97','M14 -28 Q12 -21 7 -16 Q14 -18 14 -28 M32 8 Q40 8 47 7 L39 10Z');
        });
        light('#FFFCF4E3',0,6,6,10);
        light('#E98A733D',0,11,6,6);
      },
      body(b) {
        const {fill,light,ramp,path}=b;
        fill(ramp(0,-76,0,8,[0,'#F5D1A6'],[1,'#DD9F68']));
        light('#FFF2D9',1,-26,40,70,0,.44);light('#FFFCF0',0,-56,30,31,0,.36);
        mirror(b,()=>{
          path('#B66E4291','M56 -57 Q36 -55 31 -42 Q43 -50 57 -49 M58 -35 C45 -45 33 -33 31 -28 Q40 -35 55 -27 M57 -20 Q35 -24 30 -12 Q39 -18 54 -12');
          light('#FFE8C579',34,-38,10,45);
        });
        light('#C9956B46',0,-49,23,5);
        light('#FFF9EF',0,-53,22,7,0,.42);
      },
      arm({fill,ramp,path},s) {
        fill(ramp(0,0,96,0,[0,'#FFF6DF00'],[.31,'#F1CA9B'],[.68,'#F6D3AB'],[1,'#FFFAEC']));
        for(const x of [34,54,67])path('#BC733C68','M'+(x+3*s)+' -12 q10 9 3 23 l6 -2 q5 -10 -3 -21 Z');
      },
      tail({fill,ramp},band) {
        fill(ramp(0,0,108,0,[0,'#EAB781'],[.73,'#F3C48C'],[1,'#FFF3DA']));
        for(const x of [24,42,61,78])band(x,7,'#B8714093');
        band(92,30,'#FFF1D7');
      }
    },
    // A slim Russian Blue. Long silver guard hairs on a cool, dense undercoat.
    {
      id:'silkmist',name:'雨丝 · 俄罗斯蓝猫',tag:'银蓝双层毛 · 青翠瞳',slim:true,
      rig:[1.055,1.005,1.015,.97,1.125,1.07,1.065,1.04,1.18,1.025,1.01,1.055,.69],
      coat:['#77869C','#77879C','#8798AD','#59667F','#303C55','#DAE3EB','#34435D'],
      detail:['#454050','#3F384C','#DCE5EDBC','#3037506B','#3B485D82','#B7818F'],
      ears:['#38445D','#667791','#96A4B6','#976E81','#CFABB6','#DCE3EC'],
      iris:['#162F2C','#215448','#51A377','#A8D989','#DFF7BA'],
      muzzle:['#45556F80','#CAD4DD99',4.8],
      face(b) {
        const {fill,light,path,ramp}=b;
        fill(ramp(-4,-33,4,29,[0,'#56617A'],[.34,'#728198'],[.78,'#8E9CB1'],[1,'#B9C2D0']));
        light('#B8C3D45C',-15,-24,28,11,-.36);
        light('#3D526995',0,-8,8,24);
        both(s=>{
          light('#475470',s*34,-9,13,27,-s*.3);
          light('#AABCCDCB',s*20,-14,11,4,-s*.4);
          light('#495E79AA',s*17,-5,14,11);
          light('#D8E5EB91',s*17,10,19,7,s*.22);
          light('#64758EA5',s*33,13,11,13);
        });
        mirror(b,()=>{
          path('#495C742F','M4 -35 Q9 -21 3 -10 Q13 -23 10 -32 M28 -1 Q35 -3 45 -11 L42 -5 Q36 -1 28 -1');
          path('#D5DFEE57','M30 11 Q37 10 46 6 Q36 14 30 11 M27 15 L40 14 L33 16');
        });
        light('#D2DFE886',0,21,14,9);
        light('#46546D74',0,13,14,3.8);
      },
      body(b) {
        const {fill,light,ramp,path}=b;
        fill(ramp(-46,0,47,0,[0,'#48556E'],[.42,'#8494AB'],[.76,'#71819B'],[1,'#414E66']));
        light('#BAC9D4AA',-24,-46,15,54,.19);
        light('#AEBFD397',0,-42,27,57);
        light('#3F50696E',27,-6,22,29,.43);
        light('#54648048',0,-45,17,4,.04);
        light('#D3DEEB76',-4,-49,19,5,.05);
      },
      arm({fill,ramp,light},s){
        fill(ramp(0,0,100,0,[0,'#A3B3C300'],[.4,'#8395AC'],[.77,'#627492'],[1,'#94A3B5']));
        light('#CDDEE450',77,s*4,28,5);
      },
      tail({fill,ramp,light}) {
        fill(ramp(0,0,106,0,[0,'#4D5D75'],[.52,'#8798AD'],[1,'#42506A']));
        light('#C8D4E13D',71,-3,26,6);
      }
    },
    // Lynx-point kitten. The ivory muzzle sits inside a cool striped seal mask.
    {
      id:'birchsnow',name:'晴岚 · 山猫重点',tag:'海豹山纹 · 冰川蓝瞳',tuft:true,
      rig:[1.12,1.11,1.075,1.12,1.01,1.19,.83,1.105,1.115,1.425,1,.94,.46],
      coat:['#E5D9CE','#E2D4CA','#FFFCF5','#887B75','#6B5B53','#FFF8EF','#8E776C'],
      detail:['#A26863','#6B4B49','#8B736894','#775B4F58','#9A806E62'],
      ears:['#473D3D','#6D5B55','#AFA29D','#B4827E','#F4C8BF','#FAF5ED'],
      iris:['#152942','#244B78','#5399C6','#A3D9F1','#E2FAFC'],
      muzzle:['#957C716B','#FFFEFBF5',5],bib:22,tailHair:['#CDC1B4','#342C2B'],
      face(b) {
        const {fill,ramp,path,light}=b;
        fill(ramp(0,-34,0,30,[0,'#8E7C70'],[.44,'#BBB0A7'],[1,'#FFF9F0']));
        light('#FAF3E6',0,19,40,19,0,.55);
        light('#634E46D6',0,1,15,18);
        both(s=>{
          light('#52413CED',s*22,-1,24,22,.11*s,.37);
          light('#EFE7D9DA',s*14,-13,13,4,-.3*s);
          light('#FBF4E9E8',s*15,10,12,6,.28*s,.15);
          light('#76605D80',s*39,1,12,24,.29*s);
        });
        mirror(b,()=>{
          path('#534641B5','M2 -39 Q1 -25 4 -13 Q10 -24 6 -29 L10 -23 Q11 -31 8 -39 M13 -31 Q17 -22 10 -15 Q22 -20 20 -34 M22 -36 Q27 -22 21 -17 L31 -27Z');
          path('#47363291','M24 1 Q37 -6 52 -13 Q39 2 24 3 M29 6 Q42 4 49 1 Q42 9 28 8 M27 11 Q33 12 44 10 Q38 15 27 11');
          path('#FCF8F0A1','M11 -24 Q12 -16 6 -12 L14 -17 M27 10 Q36 8 40 10 L29 11Z');
        });
        light('#F1E2D980',0,-8,4,13);light('#FFFBF4',0,17,22,10,0,.53);
      },
      body(b) {
        const {fill,ramp,light,path}=b;
        fill(ramp(0,-74,0,7,[0,'#E4DBD2'],[1,'#AB988B']));
        light('#FFFDF5',0,-25,38,72,0,.68);
        light('#FFFCF6',0,-57,48,32,0,.56);
        mirror(b,()=>path('#8F7A6A44','M53 -43 Q41 -44 34 -36 Q45 -40 53 -36 M53 -24 Q38 -27 30 -19 Q44 -21 50 -16'));
        light('#BAA39563',0,-52,28,7,.02);
        light('#FFFCF5',0,-57,31,10,0,.65);
        mirror(b,()=>{
          path('#FFFDF6DC','M0 -50 Q22 -57 31 -66 L24 -55 L28 -57 Q21 -50 6 -46 L11 -49Z');
          path('#C8B7A755','M12 -37 Q20 -42 24 -50 Q21 -41 12 -37');
        });
      },
      arm({fill,ramp,path},s){
        fill(ramp(0,0,98,0,[0,'#FAF2EB00'],[.37,'#D4C5B8'],[.7,'#B2A094'],[.83,'#F9F6F1'],[1,pearl]));
        for(const x of [39,55,68])path('#75635987','M'+(x+2*s)+' -14 q10 12 -2 27 l7 0 q8 -13 1 -27Z');
      },
      tail({fill,ramp},band){
        fill(ramp(0,0,104,0,[0,'#BFAFA3'],[.6,'#8F7D74'],[1,'#504343']));
        for(const x of [20,38,56,74,90])band(x,x===90?27:9,'#493C3BAB');
      }
    },
    // Burmese sable. The face, mitten tips and the shaded end of the tail
    // keep the dark pigment. The back picks up a warm satin reflection.
    {
      id:'cocoabean',name:'可可 · 缅甸猫',tag:'巧克力缎毛 · 蜜糖瞳',
      rig:[1.08,1.055,.97,1.01,.97,1.115,.94,1.075,1.05,1.09,.99,.98,.56],
      coat:['#80584A','#714B42','#482F2B','#57352C','#402627','#BE8B71','#412927'],
      detail:['#321F25','#E6B698','#EACBB0A6','#422A2886','#47292985','#AD7C72'],
      ears:['#3B2629','#5E3C34','#825344','#9A6960','#E7A78F','#DDBA9C'],
      iris:['#462823','#85491F','#D69640','#F5CA6D','#FFF4AC'],
      muzzle:['#DCA88578','#D7AA8E89',3.2],
      face(b) {
        const {fill,light,ramp}=b;
        fill(ramp(-9,-32,4,31,[0,'#835B4B'],[.49,'#50302B'],[1,'#926451']));
        light('#BB897171',-15,-22,29,14,-.3);
        light('#372326F3',0,-4,23,23,0,.23);
        light('#412629',0,7,21,14,0,.28);
        both(s=>{
          light('#C98C675C',s*30,-1,14,30,s*.13);
          light('#2F2024E8',s*15,-1,17,16,0,.23);
          light('#C7987E93',s*17,-14,8,3.2,-s*.25);
          light('#B38B7265',s*16,10,13,4.8,s*.11);
          light('#F7DBBD2F',s*33,15,9,26,s*.64);
        });
        light('#CD9B7F72',0,19.8,16,7);
        light('#492B2ACC',0,12.5,8,3.5);
      },
      body(b) {
        const {fill,ramp,light}=b;
        fill(ramp(-45,0,42,0,[0,'#55352E'],[.34,'#946450'],[.7,'#845342'],[1,'#482D2B']));
        light('#D0A88C8A',-17,-50,20,51,.37);
        light('#CB9A799E',0,-41,30,51);
        light('#E5BCA161',29,-45,8,48,.15);
        light('#5031318D',-29,-5,24,23,-.4);
        light('#F8DDC435',0,-57,26,9);
      },
      arm({fill,ramp,light}) {
        fill(ramp(0,0,96,0,[0,'#BD907A00'],[.38,'#815449'],[.79,'#5B3630'],[1,'#482E2B']));
        light('#BD87683B',44,-3,33,8);
      },
      tail({fill,ramp}) {fill(ramp(0,0,96,0,[0,'#885643'],[.67,'#603C33'],[1,'#412729']));}
    },
    // A little piebald with an off-centre cap, a freckle and two odd sleeves.
    {
      id:'inkdrop',name:'墨豆 · 黑白花',tag:'偏分墨斑 · 碧玉瞳',
      rig:[1.1,1.07,1.045,1.035,1.02,1.13,.91,1.08,1.14,1.17,1.02,.96,.52],
      coat:['#FBF7F0','#F4EFE8','#FFFBF5','#37353E','#423E46','#EEE7DD','#686069'],
      detail:['#CE8884','#754D4E','#9E8D878E','#55505A5B','#8F7B7357'],
      ears:['#191B24','#302E37','#514B50','#B47D7C','#E9BAB4','#FAEFE6'],
      otherEar:['#33323A','#464049','#F7F0E6','#CB888C','#F1BEBD','#FFFEF8'],
      iris:['#172F30','#28574A','#64AB89','#ABD697','#E0F6BD'],
      muzzle:['#AC887856','#FFFFFFEF',4.5],bib:23,faceHair:['#BEBAC2','#12141A'],
      white:(x,y)=>y>10 || (x>3 && y>-8) || (x>-6 && y>-22),
      tailHair:['#A2A0AC','#121521'],
      face(b){
        const {fill,ramp,path,light,put}=b;
        fill(ramp(-12,-32,6,24,[0,'#F0EBE6'],[1,'#FFFEF9']));
        path(ramp(-24,-34,-17,15,[0,'#1E2029'],[.42,'#36343D'],[1,'#302F35']),
          'M-57 -44 H0 C7 -29 -6 -24 -5 -13 Q-4 -7 -6 -1 C-8 9 -16 14 -27 9 Q-36 5 -49 10 L-61 9Z');
        path(ramp(29,-31,25,-9,[0,'#24232C'],[1,'#4C4850']),
          'M11 -46 Q9 -26 22 -20 Q27 -17 30 -12 Q35 -5 54 -8 L51 -48Z');
        light('#7C7C904F',-23,-23,20,9,-.3);
        light('#191A21AD',-17,-4,14,11);
        light('#F0CBBC72',20,8,13,6,.12);
        light('#FFFDF9',3,16,27,14);
        put('#46414A',10.8,12.7,1.62,1.21,-.43);
        put('#685B61C2',14,10,.66,.59);
      },
      body(b){
        const {fill,ramp,path,light}=b;
        fill('#FCF8F2');
        path(ramp(19,-67,53,-16,[0,'#524D56'],[.48,'#292833'],[1,'#3C3941']),
          'M62 -90 H25 C30 -73 13 -71 18 -51 C23 -31 37 -39 30 -22 Q27 -8 42 -1 L66 -2Z');
        path('#33323C','M-59 -39 C-37 -48 -29 -31 -32 -24 C-35 -11 -13 -24 -12 9 L-58 17Z');
        light('#938A9E45',33,-51,17,10,-.45);
        light('#E7DDD4A8',-24,-43,18,42);
        light('#FFFFFF',-3,-46,24,56);
      },
      arm({fill,path,ramp,light},s){
        fill(ramp(0,0,98,0,[0,'#FFF7F100'],[.46,'#F5ECE3'],[1,'#FFFEF7']));
        if(s>0) {
          path(ramp(9,-6,62,2,[0,'#46444A00'],[.44,'#2F2E38'],[1,'#3E3B43']),
            'M15 -16 C15 -7 37 -6 31 5 Q28 13 40 14 H54 Q56 8 59 8 Q74 -2 48 -16Z');
          light('#A698A83D',43,-4,24,7);
        }
      },
      tail({fill,ramp},band){
        fill(ramp(0,0,100,0,[0,'#282731'],[.56,'#4A4550'],[1,'#21232A']));
        band(95,25,'#FFFAF1');
      }
    },
    // Round lilac-and-white British kitten. Keep the bib broad and the
    // irregular white bridge narrow, with one small spot under the jaw.
    {
      id:'tarofoam',name:'芋圆 · 丁香加白',tag:'藕灰绒毛 · 杏仁瞳',
      rig:[1.15,1.145,1.105,1.13,.905,1.27,.73,1.135,.925,1.43,1.02,.87,.4],
      coat:['#B5A5A3','#BEAFAD','#FFFDF9','#948485','#7E6667','#EADCD4','#7F6E74'],
      detail:['#C68187','#805D60','#95818694','#7965685E','#9076795A','#EBB1B5'],
      ears:['#7E6D76','#A39295','#BCABA7','#CE9298','#F2C9C8','#FFF8F0'],
      iris:['#3D2420','#77462E','#C0864C','#E8B970','#FFF1B1'],
      muzzle:['#986E6557','#FFFEFBEF',4.6],bib:22,chest:'#E9DDDA',
      white:(x,y)=>y>11 || (Math.abs(x)<6&&y>-12),
      face(b){
        const {fill,path,light,ramp}=b;
        fill(ramp(-12,-38,8,25,[0,'#937F85'],[.4,'#B6A5A4'],[.88,'#D9C7BE'],[1,'#C6B4AC']));
        light('#E6DBD5A7',-15,-25,23,12,-.31);
        both(s=>{
          light('#906F75AD',s*19,-3,17,15);
          light('#F8EDE5A1',s*20,-12,10,5,-s*.32);
          light('#9E898FBB',s*39,5,11,26,s*.18);
        });
        path('#FFFCF7','M-58 12 C-35 21 -31 10 -19 11 C-5 12 -5 0 -5 -12 Q-5 -18 0 -20 Q-3 -13 2 -7 C7 0 2 9 19 10 Q35 9 54 17 L55 51 H-58Z');
        light('#FFFCF4D4',-2,-2,6,13);
        light('#F0B6AE66',-22,13,11,5,-.1);light('#EEB5B358',23,13,10,4);
        light('#FDFBF7',0,18,23,13,0,.4);
      },
      body(b){
        const {fill,ramp,light,path}=b;
        fill(ramp(-48,0,47,0,[0,'#8B7880'],[.42,'#C0B0AE'],[.78,'#B9A5A2'],[1,'#89777B']));
        path('#FEFAF7','M-36 -84 C-43 -42 -21 -52 -23 -30 Q-27 -18 -12 7 L15 7 C16 -25 38 -48 33 -82Z');
        light('#FFFDF9',0,-46,30,61,0,.64);
        light('#F1E2DD59',27,-39,13,52,.15);
        path('#C2ABA341','M-19 -54 Q0 -44 20 -56 Q3 -45 -1 -46 Q-16 -50 -19 -54');
        light('#FFFDFB',0,-36,18,10);
      },
      arm({fill,ramp,path},s){
        fill(ramp(0,0,80,0,[0,'#E1D2CD00'],[.34,'#C6B5B1'],[.74,'#A89598'],[1,'#FCF8F4']));
        path('#FFFDF9','M'+(s>0?62:52)+' -14 q13 13 0 28 H127 V-14Z');
      },
      tail({fill,ramp,light}){
        fill(ramp(0,0,101,0,[0,'#B3A29F'],[.7,'#A29093'],[1,'#84717A']));
        light('#EDDBD655',65,-4,34,6);
      }
    },
    // Narrow broken bars follow the cheekbones and curve around the flanks.
    {
      id:'hazelbrook',name:'榛子 · 棕鲭鱼斑',tag:'栗棕细斑 · 苔绿瞳',slim:true,
      rig:[1.065,1.025,1.055,1,1.085,1.145,.99,1.07,1.125,1.19,1.03,1.01,.63],
      coat:['#A37B56','#B58F69','#F8EBD3','#69503D','#3B2B27','#E6C69A','#49352F'],
      detail:['#A7665A','#643F34','#765A49C5','#57403378','#694A397B','#C98478'],
      ears:['#392D29','#6F5240','#A37E5B','#B8756B','#E9B6A0','#FFF3D5'],
      iris:['#212F27','#344631','#749259','#C5CC70','#E9F6A8'],
      muzzle:['#6F4D3A94','#FFFCEDFA',5],bib:13,
      face(b){
        const {fill,light,path,ramp}=b;
        fill(ramp(1,-32,0,31,[0,'#624735'],[.41,'#A68059'],[.72,'#CEAD7C'],[1,'#F2DBAC']));
        light('#EDC688',0,-5,8,18);
        light('#FFF4D5',0,18,25,16,0,.52);
        eyeSpectacles(b,'#FFEABEE9','#593B27EF');
        mirror(b,()=>{
          light('#5036257C',37,-8,13,15);
          light('#EFC574C0',16,-17,12,7,-.48);
          path('#473025EA','M0 -38 Q-1 -28 3 -16 Q6 -26 4 -31 Q10 -25 10 -11 Q17 -19 11 -36 L7 -33 L7 -39Z M17 -35 Q24 -23 14 -16 Q25 -20 25 -33Z M27 -34 Q34 -24 24 -16 Q33 -19 37 -29Z');
          path('#3E2B25CE','M22 4 Q33 -3 52 -13 Q43 0 27 4 Q36 -1 22 4 M27 7 Q35 7 47 1 Q40 9 29 9 M27 13 Q44 11 48 9 Q38 15 34 14Z');
          path('#FBE3AE99','M6 -12 Q10 -18 16 -18 Q11 -16 9 -12 M28 5 Q33 5 43 0 Q38 5 28 6Z');
          path('#593B2DBB','M7 3 Q6 9 12 12 Q6 11 6 5');
          light('#F5E1BFCB',15,13,11,6,.2);
        });
        light('#ECD6B1',0,1,4,7,0,.2);
      },
      body(b) {
        const {fill,ramp,path,light}=b;
        fill(ramp(0,-71,0,6,[0,'#926B49'],[.68,'#BC9163'],[1,'#A97C53']));
        light('#F7E5C6',1,-33,27,52,0,.52);
        light('#FFF2D4',0,-62,36,22,0,.36);
        mirror(b,s=>{
          for(const [x,y] of [[28,-52],[30,-38],[27,-22],[32,-10]]){
            path('#483228AF','M'+x+' '+(y+s)+' q5 -14 27 -14 l1 9 q-15 -4 -28 5Z');
            path('#774A32BF','M'+(x+3)+' '+(y+s+4)+' q9 -8 22 -4 q-10 -1 -22 4Z');
          }
          path('#62432F79','M4 -49 Q17 -54 22 -63 Q16 -50 4 -49 M2 -40 Q11 -41 14 -49 Q14 -40 2 -40');
          light('#FCDEA83B',36,-18,17,36,.23);
        });
      },
      arm({fill,ramp,path},s){
        fill(ramp(0,0,94,0,[0,'#F0D4A400'],[.36,'#BC9464'],[.73,'#D9B587'],[1,'#FFF1D9']));
        for(const x of [31,47,63])path('#513628AE','M'+(x+2*s)+' -12 q9 12 0 25 h6 q9 -12 0 -25Z');
        path('#FFF6E5','M79 -15 Q90 -3 78 14 H123 V-15Z');
      },
      tail({fill,ramp},band){
        fill(ramp(0,0,82,0,[0,'#A57950'],[1,'#B48D65']));
        for(const x of [12,27,42,57,72,87])band(x,x===87?32:7,'#47332B');
      }
    },
    // Turkish Van: milk-white coat, ginger crown with a split and a plumed tail.
    {
      id:'sunbay',name:'橙屿 · 土耳其梵猫',tag:'橘冠蓬尾 · 鸳鸯瞳',tuft:true,
      rig:[1.09,1.08,1.035,1.04,1.055,1.18,.91,1.12,1.145,1.44,1.01,.985,.51],
      coat:['#FAF7F0','#F9F4EB','#FFFDF8','#CA7441','#9F7455','#FFFFFD','#CBA990'],
      detail:['#DB8C87','#895959','#A785748F','#91766357','#A28C7F54','#EDACA9'],
      ears:['#C07142','#DF945F','#F3D4B2','#D08B87','#F6C8BD','#FFF8EE'],
      otherEar:['#DD8D52','#E9AA79','#F7D9B9','#D59288','#F6C7C1','#FFFDF8'],
      iris:['#192E41','#294E71','#508FB4','#94CEDC','#D3F6F3'],
      otherEye:['#442616','#7C481F','#C5873E','#F0C068','#FFEDB5'],
      muzzle:['#AD83775F','#FFFFFFFA',4.1],bib:31,faceHair:['#FFE2B9','#A84A20'],tailHair:['#FFE6B8','#933713'],
      white:(x,y)=>y>0||Math.abs(x)<7,
      face(b){
        const {fill,path,ramp,light}=b;
        fill(ramp(0,-30,0,32,[0,'#F9F0E1'],[.64,'#FFFDFB'],[1,'#FAF4EC']));
        path(ramp(0,-33,0,10,[0,'#BE622C'],[.53,'#DC8144'],[1,'#F4BE83']),
          'M-65 -46 H-3 Q-4 -29 -8 -20 Q-9 -16 -19 -13 C-30 -10 -28 4 -44 8 L-60 6Z');
        path(ramp(0,-34,0,3,[0,'#C76732'],[1,'#EFAD6F']),
          'M3 -42 C9 -36 5 -25 17 -20 C25 -17 31 -18 34 -7 Q39 0 58 -4 L58 -45Z');
        mirror(b,s=>{
          path('#9C472A79','M10 -39 Q18 -28 11 -20 Q20 -24 18 -35 M21 -36 Q27 -30 24 -21 Q32 -26 28 -33Z');
          light('#FFCC8876',26,-20,12,10);
          light('#B7978262',17,-6,13,7);
          light('#F6AD9857',23,11,9,4.4,.1,.18);
          light('#FEFAF8',13,6,11,4);
        });
        light('#FFFDF6',0,-10,7,19,.15,.34);
        light('#FFFEFB',0,18,24,14);
      },
      body(b) {
        const {fill,light,ramp,path}=b;
        fill(ramp(-49,0,46,0,[0,'#DDCDC0'],[.21,'#FAF7EE'],[.7,'#FFFEFA'],[1,'#E9DACD']));
        path(ramp(30,-39,42,-2,[0,'#EDAD78'],[1,'#CB713B']),
          'M60 -36 C35 -47 28 -26 33 -18 Q37 -10 30 5 L66 7Z');
        path('#B364387B','M59 -30 Q40 -30 33 -21 Q45 -26 57 -21 M58 -13 Q39 -18 35 -10 L56 -7');
        light('#FFFFFF',0,-49,36,54,0,.63);
        light('#E4CFB980',0,-52,28,5);
        light('#FFFDFB',0,-57,29,9,0,.47);
      },
      arm({fill,ramp,light,path},s) {
        fill(ramp(0,0,95,0,[0,'#FEFBF500'],[.36,'#F5EEE6'],[.78,'#FCF6EF'],[1,pearl]));
        if(s<0){
          path(ramp(25,0,63,0,[0,'#E7A16900'],[.52,'#E69D67'],[1,'#F4C89A']),
            'M22 17 Q23 1 36 1 Q55 -6 57 3 Q59 8 68 15Z');
          light('#EBA96780',46,5,16,6);
        }
      },
      tail({fill,ramp,light},band){
        fill(ramp(0,0,106,0,[0,'#D77D46'],[.53,'#E89655'],[1,'#B95F31']));
        for(const x of [33,51,69,86])band(x,8,'#A2482897');
        light('#F5BC7F80',64,-4,26,6);
      }
    }
  ].map(portrait);

  // Ragged clumps of copper and black woven along the direction of growth.
  function brindle({ctx},seed,patches) {
    const random=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296);
    ctx.save();
    for(const [cx,cy,w,h,dir] of patches) {
      for(let i=0;i<w*h*.42;i++) {
        const a=random()*Math.PI*2,r=Math.sqrt(random());
        const x=cx+w*r*Math.cos(a), y=cy+h*r*Math.sin(a);
        const heading=dir+(random()-.5)*.85;
        const len=1.1+random()*4.1, dx=len*Math.cos(heading),dy=len*Math.sin(heading);
        ctx.fillStyle=['#F2AC65','#B55424','#EEA357','#3C2826','#201C23'][Math.floor(random()*5)];
        ctx.globalAlpha=(1-r*.71)*(.38+random()*.61);
        ctx.beginPath();ctx.moveTo(x,y);
        ctx.quadraticCurveTo(x+.55*dx-.26*dy,y+.55*dy+.26*dx,x+dx,y+dy);
        ctx.quadraticCurveTo(x+.4*dx+.17*dy,y+.4*dy-.17*dx,x,y);
        ctx.fill();
      }
    }
    ctx.restore();
  }

  // Explicit seeds keep the approved hairs stable when reordering cards.
  const pair = [
    {
      id:'reedbank',seed:8549,name:'麦穗 · 狸花加白',tag:'斜襟白袜 · 橄榄瞳',slim:true,
      rig:[1.055,1.065,1.09,1.015,1.095,1.07,1.04,1.13,1.13,1.11,1.04,.985,.7],
      posture:{tailRootY:1,hindLegWidth:.98},
      coat:['#938271','#FBF7F0','#FFFEFA','#534138','#473A32','#F3DDC3','#403027'],
      detail:['#D88981','#805452','#8371649D','#604F486B','#82675778'],
      ears:['#2E2826','#695548','#A3896B','#B87772','#F0BFAD','#FFEFDD'],
      iris:['#25301F','#455521','#859C38','#CADE7D','#F3FFBE'],
      muzzle:['#A678675F','#FFFFFFEB',4.7],bib:21,tailHair:['#DFC492','#261F1F'],
      white:(x,y)=>y>9||(y>-27&&x>-6&&x<4+y*.32)||(y>-13&&x<14&&x>0),
      face(b) {
        const {fill,ramp,path,light,put}=b;
        fill(ramp(1,-33,-2,29,[0,'#4F4237'],[.54,'#AA9072'],[.85,'#ECCC9C'],[1,pearl]));
        eyeSpectacles(b,'#F8DFB5FC','#39291FEF');
        mirror(b,()=>{
          light('#514238A8',35,-8,13,20,-.29);
          path('#2E2623E6','M0 -42 L4 -14 Q8 -25 6 -37Z M7 -37 Q12 -23 8 -12 Q14 -17 15 -27 L17 -23 L15 -41Z M18 -37 Q23 -27 16 -18 Q27 -22 25 -33Z M32 -34 Q33 -23 25 -16 Q37 -20 38 -31Z');
          path('#312724F4','M23 4 Q35 -5 52 -16 Q47 -6 36 -2 L39 -2 Q35 0 23 4 M28 6 Q38 5 48 -1 Q43 6 31 8 M29 12 Q37 10 48 8 Q43 13 29 12');
          path('#F3CE94CF','M10 -12 Q15 -14 18 -24 Q18 -17 10 -12 M26 5 L42 -2 Q38 3 26 5');
        });
        // One narrow notch climbs through the tabby crown. The wider
        // white cheek runs into the same side as the white shoulder.
        path(ramp(0,-30,0,29,[0,'#F5EBDD'],[.64,'#FFFFFC'],[1,'#F9F4EA']),
          'M-56 15 C-40 17 -22 10 -14 11 L-16 10 Q-6 9 -7 -4 Q-6 -8 -9 -13 L-7 -12 Q-7 -24 -2 -30 Q-4 -21 1 -17 L-1 -19 Q4 -14 4 -10 Q13 -9 19 -16 L17 -14 C30 -15 27 -6 38 -5 Q51 -1 58 -2 V45 H-55Z');
        light('#BF906B60',18,-4,13,10);light('#F6C2AE5E',23,11,11,5);
        light('#FDFBF5',1,11,12,12);put('#886D54D0',-12.3,13.4,1.43,1,-.58);
      },
      body(b) {
        const {fill,ramp,path,light}=b;
        fill(ramp(-48,0,46,0,[0,'#756050'],[.35,'#C4A886'],[.9,'#93775C'],[1,'#6B5649']));
        mirror(b,s=>{
          for(const y of [-58,-42,-29,-16,-4])path('#392C26D8','M54 '+(y+s)+' q-17 -3 -31 11 q16 -7 32 -4Z');
        });
        path('#FFFDF9','M-33 -84 Q-20 -67 -24 -58 L-27 -60 C-18 -55 -29 -39 -23 -28 Q-13 -21 -19 10 H32 C29 -1 18 -8 28 -26 Q33 -33 43 -34 Q60 -42 54 -65 L60 -86Z');
        light('#F4EEE5',3,-42,29,71,0,.44);
        light('#FFFFFF',4,-55,33,19,0,.36);
      },
      arm({fill,path,ramp},s) {
        fill(ramp(0,0,104,0,[0,'#FFFFF700'],[.42,'#F1E9DB'],[.83,'#FEFDF7'],[1,'#FFFFFF']));
        if(s>=0)return;
        path('#AD8E6C','M9 -15 Q23 -5 18 14 H64 Q76 6 62 -15Z');
        for(const x of [24,38,52])path('#42322BE7','M'+x+' -12 q13 9 0 23 h7 q12 -12 -1 -23Z');
      },
      tail({fill,ramp},band) {
        fill(ramp(0,0,105,0,[0,'#715848'],[.54,'#BBA17D'],[1,'#634E40']));
        for(const x of [16,32,48,63,80,92])band(x,x===92?26:8,'#352C29');
      }
    },
    {
      id:'emberfleck',seed:8658,name:'松露 · 黑橘玳瑁',tag:'墨底碎橘 · 金绿瞳',slim:true,
      rig:[1.07,1.015,1.075,1.01,1.04,1.11,.99,1.05,1.165,1.05,1.025,.985,.59],
      posture:{tailRootY:-3,hindLegWidth:1.04},
      coat:['#353036','#3F3332','#372B29','#28252A','#241E21','#DDAC86','#100F16'],
      detail:['#5C3735','#FFCEAB','#FFE0BDB8','#281E239A','#9B72637A','#BD7E74'],
      ears:['#17161D','#312931','#514242','#9E6861','#DEAB98','#E3C1AF'],
      otherEar:['#211A1F','#5C3727','#AB6740','#985E51','#E7A18F','#FFDAB3'],
      iris:['#303017','#585818','#A79932','#DEDD64','#FEFFA9'],
      muzzle:['#624036C4','#FFCB8E61',4.3],cleft:'#C598838B',
      earDetail(b,s) {
        b.path(s>0?'#D78348':'#A75E32',s>0?'M-4 -101 L13 -87 L10 -68 L7 -77 L4 -72 L5 -86 L-3 -80Z M26 -57 L35 -46 L35 -14 L16 -23Z':'M-36 -55 L-18 -65 L-23 -50 L-15 -56 L-21 -35 L-39 -20Z');
      },
      face(b) {
        const {fill,ramp,path,light}=b;
        fill(ramp(-14,-29,9,28,[0,'#1E1E25'],[.56,'#403536'],[1,'#59413B']));
        light('#A88F8448',-16,-21,27,12,-.3);
        light('#100F1CEF',-15,-1,18,14);
        light('#1F1B22EE',23,-4,21,20);
        path(ramp(0,-36,3,20,[0,'#9F4A27'],[.52,'#D07837'],[1,'#F3AF69']),
          'M-11 -43 L2 -37 L-1 -30 Q-5 -24 0 -16 L0 -21 Q5 -17 4 -12 L6 -14 Q9 -11 3 -4 L4 -8 Q-3 -3 0 1 L-2 1 Q4 8 -7 12 L-4 9 L-14 12 L-12 10 Q-17 11 -22 7 L-13 8 Q-9 7 -7 1 L-6 4 Q-8 -2 -4 -9 L-7 -5 Q-4 -16 -11 -23 L-7 -21Z M40 -39 L44 -14 Q38 -5 34 -8 L35 -6 Q27 -4 29 -9 L32 -8 L24 -14 L25 -11 L17 -15 L19 -18 L16 -23 L22 -20Z M30 5 Q37 1 51 -2 L45 12 L42 9 L34 14 L37 11 Q32 13 27 10 L31 9 L24 7Z');
        path('#F3B370E0','M-36 -14 L-33 -9 L-23 -10 L-26 -8 L-21 -9 Q-28 -4 -36 -6Z M6 14 Q13 12 14 17 L19 17 Q12 22 3 20 L6 19 L1 17Z M21 -23 Q30 -19 34 -25 L28 -19 L30 -20 L26 -14Z');
        path('#32282A','M-5 -29 Q-3 -17 2 -15 L-5 -20 L-7 -19Z M-8 4 L-2 0 L-3 7Z M25 -32 L26 -20 L29 -26 L28 -19 Q39 -18 40 -13 L30 -13 L33 -10 L25 -13Z M35 7 L47 0 L44 5Z');
        brindle(b,625,[[-34,-4,10,18,-.25],[-17,-17,11,10,-1.4],[-5,-18,8,24,-1.7],[20,-24,12,10,-.96],[30,-11,11,8,-.68],[36,9,12,9,.14],[16,20,15,5,.3],[-14,12,10,5,2.95]]);
        light('#FCBA6E97',-2,-10,4,11,-.2);
        light('#E5975764',-13,11,16,6,-.12);
        light('#FFDDAB69',13,-12,8,4,-.42);
        light('#30212AEA',2,14,7,4);
      },
      body(b) {
        const {fill,ramp,path,light}=b;
        fill(ramp(-48,-44,48,-38,[0,'#271F24'],[.45,'#4E3F3A'],[.88,'#2B282D'],[1,'#211D24']));
        path(ramp(-42,-61,25,-9,[0,'#925033'],[.55,'#E49A56'],[1,'#AE5829']),
          'M-54 -70 L-18 -80 Q-12 -60 -24 -51 L-20 -54 L-26 -46 Q-30 -41 -37 -44 L-32 -42 L-42 -37 L-39 -26 L-49 -30Z M33 -56 L40 -60 L49 -53 L43 -46 L46 -48 Q40 -36 36 -37 L37 -32 L31 -34 L29 -30 Q24 -42 34 -49Z M-12 -57 L-7 -61 Q-1 -53 9 -56 L13 -61 L20 -58 Q16 -48 4 -47 L7 -44 L-4 -48 L-9 -45Z M-17 -19 Q-16 -2 -9 -6 L-7 -11 L-2 -5 L4 -9 L12 10 H-18Z');
        brindle(b,409,[[-35,-52,13,17,2],[-33,-18,11,15,1.8],[1,-42,12,24,1.6],[32,-45,13,14,1.3],[37,-13,11,9,1.32],[-5,-7,13,9,1.6]]);
        light('#F6A45757',-39,-43,9,29,-.15);
      },
      arm(b,s) {
        b.fill(b.ramp(0,0,102,0,[0,'#2C212A00'],[.34,'#493E39'],[1,'#231D21']));
        b.path('#D98546',s<0?'M31 -15 Q44 -3 33 11 L41 5 L40 15 L53 14 Q45 4 59 -1 L54 -3 L62 -12Z M79 -12 L101 -4 L109 5 L91 4 L90 9 L83 5 L85 0Z':'M58 14 L73 0 L69 5 L76 6 L82 -10 L78 -12 L70 -9 L64 -12 L61 -4 L48 6Z');
        brindle(b,88+s,[[47,1,22,11,0],[85,0,13,9,.1]]);
      },
      tail(b) {
        b.fill('#31292B');
        b.path('#BC6435','M27 -11 Q41 -3 34 14 H54 L48 7 L57 5 L42 1 L48 -5 L38 -6 L47 -11Z M75 11 Q67 3 72 -8 L79 -5 L82 -10 L88 -7 L82 8Z');
        brindle(b,717,[[41,1,18,11,0],[79,0,13,10,0]]);
      }
    }
  ].map(portrait);

  return [...pair,...first];
};
