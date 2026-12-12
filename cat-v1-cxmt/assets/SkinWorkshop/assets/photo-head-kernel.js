// Generated from geometry/photo-head.c. Run geometry/build-web.py to rebuild.
window.createKuroPhotoHeadKernel = function () {

function asmFunc(imports) {
 var buffer = new ArrayBuffer(4194304);
 var HEAP8 = new Int8Array(buffer);
 var HEAP16 = new Int16Array(buffer);
 var HEAP32 = new Int32Array(buffer);
 var HEAPU8 = new Uint8Array(buffer);
 var HEAPU16 = new Uint16Array(buffer);
 var HEAPU32 = new Uint32Array(buffer);
 var HEAPF32 = new Float32Array(buffer);
 var HEAPF64 = new Float64Array(buffer);
 var Math_imul = Math.imul;
 var Math_fround = Math.fround;
 var Math_abs = Math.abs;
 var Math_clz32 = Math.clz32;
 var Math_min = Math.min;
 var Math_max = Math.max;
 var Math_floor = Math.floor;
 var Math_ceil = Math.ceil;
 var Math_trunc = Math.trunc;
 var Math_sqrt = Math.sqrt;
 var global$0 = 1048576;
 var global$1 = 1785856;
 function $0($0_1, $1_1, $2_1, $3, $4, $5, $6, $7, $8, $9) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3 = Math_fround($3);
  $4 = Math_fround($4);
  $5 = Math_fround($5);
  $6 = Math_fround($6);
  $7 = Math_fround($7);
  $8 = Math_fround($8);
  $9 = $9 | 0;
  var $10 = Math_fround(0), $11 = Math_fround(0), $12 = 0, $13 = 0, $14 = 0, $15 = 0, $16 = 0, $17 = 0, $18 = 0, $19 = 0, $20 = 0, $21 = Math_fround(0), $22 = 0, $23 = 0, $24 = Math_fround(0), $25 = 0, $26 = Math_fround(0), $27 = Math_fround(0), $28 = Math_fround(0), $29 = 0, $30 = Math_fround(0), $31 = 0, $32 = 0, $33 = 0, $34 = Math_fround(0), $35 = 0, $36 = Math_fround(0), $37 = Math_fround(0), $38 = Math_fround(0), $39 = Math_fround(0), $40 = Math_fround(0), $41 = 0, $42 = 0, $43 = 0, $44 = 0, $45 = Math_fround(0), $46 = Math_fround(0), $47 = Math_fround(0), $48 = Math_fround(0), $49 = Math_fround(0), $50 = 0, $51 = 0, $52 = 0, $53 = 0, $54 = 0, $55 = 0, $56 = 0, $57 = 0, $58 = 0;
  block : {
   if ($1_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   if ($2_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   $18 = $0_1 + 3 | 0;
   $22 = $9 - 4 | 0;
   $15 = $1_1 << 2;
   $23 = 0 - $15 | 0;
   while (1) {
    $20 = $16 + 1 | 0;
    $12 = $22;
    $13 = $18;
    $14 = 0;
    while (1) {
     block2 : {
      if (!HEAPU8[$13 | 0]) {
       HEAP32[$12 + 4 >> 2] = 0;
       break block2;
      }
      $19 = $14 + 1 | 0;
      $10 = Math_fround(($19 >>> 0 < $20 >>> 0 ? $19 : $20) >>> 0);
      block4 : {
       block5 : {
        if ($14) {
         $11 = Math_fround(HEAPF32[$12 >> 2] + Math_fround(1.0));
         $10 = $10 > $11 ? $11 : $10;
         if (!$16) {
          break block4
         }
         $25 = $12 + $23 | 0;
         $11 = Math_fround(HEAPF32[$25 >> 2] + Math_fround(1.414199948310852));
         $21 = Math_fround(HEAPF32[$25 + 4 >> 2] + Math_fround(1.0));
         $10 = $10 > $21 ? $21 : $10;
         if (!($11 < $10)) {
          break block5
         }
         $10 = $11;
         break block5;
        }
        if (!$16) {
         break block4
        }
        $11 = Math_fround(HEAPF32[($12 + $23 | 0) + 4 >> 2] + Math_fround(1.0));
        $10 = $10 > $11 ? $11 : $10;
       }
       if (($1_1 | 0) <= ($19 | 0)) {
        break block4
       }
       $11 = Math_fround(HEAPF32[($12 + $23 | 0) + 8 >> 2] + Math_fround(1.414199948310852));
       if (!($11 < $10)) {
        break block4
       }
       $10 = $11;
      }
      HEAPF32[$12 + 4 >> 2] = $10;
     }
     $12 = $12 + 4 | 0;
     $13 = $13 + 4 | 0;
     $14 = $14 + 1 | 0;
     if (($14 | 0) != ($1_1 | 0)) {
      continue
     }
     break;
    };
    $22 = $15 + $22 | 0;
    $18 = $15 + $18 | 0;
    $16 = $20;
    if (($16 | 0) != ($2_1 | 0)) {
     continue
    }
    break;
   };
   $22 = 0 - ($1_1 << 2) | 0;
   $16 = ((Math_imul($1_1, $2_1) << 2) + $9 | 0) - 4 | 0;
   $18 = (Math_imul(($2_1 << 2) + 4 | 0, $1_1) + $9 | 0) - 8 | 0;
   $25 = ($1_1 | 0) <= 0;
   $33 = $2_1 - 1 | 0;
   $12 = $33;
   while (1) {
    $20 = $12;
    block6 : {
     if ($25) {
      break block6
     }
     $14 = 1;
     $23 = $12 + 1 | 0;
     $19 = $2_1 - $12 | 0;
     $15 = $18;
     $12 = $16;
     $13 = $1_1;
     while (1) {
      $11 = Math_fround((($14 | 0) < ($19 | 0) ? $14 : $19) | 0);
      $10 = HEAPF32[$12 >> 2];
      $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > $11 ? $11 : $10;
      block8 : {
       block9 : {
        if (($1_1 | 0) > ($13 | 0)) {
         $11 = Math_fround(HEAPF32[$12 + 4 >> 2] + Math_fround(1.0));
         $10 = $10 > $11 ? $11 : $10;
         if (($2_1 | 0) <= ($23 | 0)) {
          break block8
         }
         $11 = Math_fround(HEAPF32[$15 + 4 >> 2] + Math_fround(1.0));
         $10 = $10 > $11 ? $11 : $10;
         $11 = Math_fround(HEAPF32[$15 + 8 >> 2] + Math_fround(1.414199948310852));
         if (!($10 > $11)) {
          break block9
         }
         $10 = $11;
         break block9;
        }
        if (($2_1 | 0) <= ($23 | 0)) {
         break block8
        }
        $11 = Math_fround(HEAPF32[$15 + 4 >> 2] + Math_fround(1.0));
        $10 = $10 > $11 ? $11 : $10;
       }
       if (($13 | 0) == 1) {
        HEAPF32[$12 >> 2] = $10;
        break block6;
       }
       $11 = Math_fround(HEAPF32[$15 >> 2] + Math_fround(1.414199948310852));
       if (!($11 < $10)) {
        break block8
       }
       $10 = $11;
      }
      HEAPF32[$12 >> 2] = $10;
      $14 = $14 + 1 | 0;
      $15 = $15 - 4 | 0;
      $12 = $12 - 4 | 0;
      $13 = $13 - 1 | 0;
      if ($13 + 1 >>> 0 > 1) {
       continue
      }
      break;
     };
    }
    $18 = $18 + $22 | 0;
    $16 = $16 + $22 | 0;
    $12 = $20 - 1 | 0;
    if (($20 | 0) > 0) {
     continue
    }
    break;
   };
   $10 = Math_fround(Math_fround($7 - $5) * Math_fround(1.2200000286102295));
   $36 = $10 < Math_fround(.3499999940395355) ? Math_fround(.3499999940395355) : $10 > Math_fround(.6000000238418579) ? Math_fround(.6000000238418579) : $10;
   $12 = $5 >= Math_fround(0.0);
   $18 = !$12 | !($5 < $7);
   $34 = $12 ? Math_fround(.08500000089406967) : Math_fround(.125);
   $37 = $12 ? Math_fround(.03999999910593033) : Math_fround(.0560000017285347);
   $13 = $1_1 << 2;
   $38 = Math_fround(Math_fround($6 + $8) * Math_fround(.5));
   $28 = Math_fround(Math_fround($5 + $7) * Math_fround(.5));
   $27 = Math_fround($1_1 | 0);
   $39 = Math_fround($2_1 | 0);
   $15 = 0;
   $16 = $9;
   while (1) {
    if (($1_1 | 0) > 0) {
     $10 = Math_fround(Math_fround(Math_fround($15 >>> 0) + Math_fround(.5)) / $39);
     $11 = Math_fround(Math_fround($10 + Math_fround(-.15000000596046448)) / Math_fround(.25999999046325684));
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > Math_fround(1.0) ? Math_fround(1.0) : $11;
     $21 = Math_fround(Math_fround($11 * $11) * Math_fround(Math_fround(3.0) - Math_fround($11 + $11)));
     $11 = Math_fround(Math_fround(Math_fround(1.159999966621399) - $10) / Math_fround(.33000001311302185));
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > Math_fround(1.0) ? Math_fround(1.0) : $11;
     $21 = Math_fround($21 * Math_fround(Math_fround($11 * $11) * Math_fround(Math_fround(3.0) - Math_fround($11 + $11))));
     $30 = Math_fround(Math_fround($21 * Math_fround(.23999999463558197)) + Math_fround(.11999999731779099));
     $11 = Math_fround(Math_fround(Math_fround(1.1200000047683716) - $10) / Math_fround(.2800000011920929));
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > Math_fround(1.0) ? Math_fround(1.0) : $11;
     $24 = Math_fround(Math_fround($11 * $11) * Math_fround(Math_fround(3.0) - Math_fround($11 + $11)));
     $11 = Math_fround(Math_fround(Math_fround($10 - $38) + Math_fround(.2800000011920929)) / Math_fround(.27000001072883606));
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > Math_fround(1.0) ? Math_fround(1.0) : $11;
     $26 = Math_fround(Math_fround(Math_fround(Math_fround($24 * Math_fround(Math_fround($11 * $11) * Math_fround(Math_fround(3.0) - Math_fround($11 + $11)))) * Math_fround(.3199999928474426)) + Math_fround(.15000000596046448)) * Math_fround(.5299999713897705));
     $11 = Math_fround($10 - $4);
     $10 = Math_fround(Math_fround($11 + Math_fround(-.07000000029802322)) / Math_fround(.14000000059604645));
     $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
     $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
     $40 = Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10)));
     $10 = Math_fround(Math_fround($11 + Math_fround(.05999999865889549)) / Math_fround(.20000000298023224));
     $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
     $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
     $45 = Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10)));
     $10 = Math_fround(Math_fround($11 + Math_fround(-.04500000178813934)) / Math_fround(.20000000298023224));
     $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
     $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
     $46 = Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10)));
     $14 = 0;
     $24 = Math_fround(Math_fround(Math_fround(1.0) - $21) * Math_fround(-.10000000149011612));
     $12 = $16;
     while (1) {
      $21 = Math_fround(Math_fround(Math_fround($14 >>> 0) + Math_fround(.5)) / $27);
      $11 = Math_fround($21 - $3);
      $10 = Math_fround($11 / Math_fround(.12999999523162842));
      $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
      $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
      $47 = Math_fround($45 * Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10))));
      $10 = Math_fround($11 / Math_fround(.30000001192092896));
      $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
      $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
      $48 = Math_fround($46 * Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10))));
      $10 = Math_fround(HEAPF32[$12 >> 2] + Math_fround(-.5));
      $10 = Math_fround(Math_fround($10 + $10) / $27);
      $10 = $10 < Math_fround(0.0) ? Math_fround(1.0) : Math_fround(Math_fround(1.0) - ($10 > Math_fround(1.0) ? Math_fround(1.0) : $10));
      $10 = Math_fround($30 * Math_fround(Math_sqrt(Math_fround(Math_fround(1.0) - Math_fround($10 * $10)))));
      block13 : {
       if ($18) {
        $21 = $34;
        $11 = $37;
        break block13;
       }
       $11 = Math_fround(Math_fround(Math_fround(Math_abs($11)) + Math_fround(-.10499999672174454)) / Math_fround(.1599999964237213));
       $11 = Math_fround(Math_fround(1.0) - Math_fround($11 * $11));
       $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > Math_fround(1.0) ? Math_fround(1.0) : $11;
       $49 = Math_fround($10 * Math_fround(.4699999988079071));
       $10 = Math_fround(Math_fround($21 - $28) / $36);
       $10 = $10 < Math_fround(-1.0) ? Math_fround(-1.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
       $10 = Math_fround(Math_fround(Math_fround($40 * Math_fround(Math_fround($11 * $11) * Math_fround(Math_fround(3.0) - Math_fround($11 + $11)))) * Math_fround(.03099999949336052)) + Math_fround($49 + Math_fround($26 * Math_fround(Math_sqrt(Math_fround(Math_fround(1.0) - Math_fround($10 * $10)))))));
       $21 = Math_fround(.08500000089406967);
       $11 = Math_fround(.03999999910593033);
      }
      HEAPF32[$12 >> 2] = Math_fround($24 + Math_fround(Math_fround($11 * $47) + Math_fround(Math_fround($21 * $48) + $10))) * $27;
      $12 = $12 + 4 | 0;
      $14 = $14 + 1 | 0;
      if (($14 | 0) != ($1_1 | 0)) {
       continue
      }
      break;
     };
    }
    $16 = $13 + $16 | 0;
    $15 = $15 + 1 | 0;
    if (($15 | 0) != ($2_1 | 0)) {
     continue
    }
    break;
   };
   $10 = Math_fround($27 * Math_fround(.03500000014901161));
   $10 = $10 < Math_fround(1.0) ? Math_fround(1.0) : $10 > Math_fround(11.0) ? Math_fround(11.0) : $10;
   block15 : {
    if (Math_fround(Math_abs($10)) < Math_fround(2147483648.0)) {
     $19 = ~~$10;
     break block15;
    }
    $19 = -2147483648;
   }
   $12 = Math_imul($19, $1_1 << 3 | 4);
   $18 = $19 << 2;
   $29 = $1_1 << 2;
   $14 = Math_imul($29 + 8 | 0, $19);
   $13 = Math_imul($19, $29);
   $16 = Math_imul($1_1 + 1 | 0, $19) << 2;
   $4 = Math_fround($4 + Math_fround(-.17000000178813934));
   $21 = $4 < Math_fround(.20000000298023224) ? Math_fround(.20000000298023224) : $4 > Math_fround(.6499999761581421) ? Math_fround(.6499999761581421) : $4;
   $34 = Math_fround($33 | 0);
   $4 = Math_fround($21 * $34);
   block17 : {
    if (Math_fround(Math_abs($4)) < Math_fround(2147483648.0)) {
     $25 = ~~$4;
     break block17;
    }
    $25 = -2147483648;
   }
   $43 = $1_1 - $19 | 0;
   $44 = $2_1 - $19 | 0;
   $33 = $0_1 + $12 | 0;
   $50 = $0_1 + $18 | 0;
   $51 = $0_1 + $14 | 0;
   $52 = $0_1 + $13 | 0;
   $53 = $0_1 + $16 | 0;
   $54 = $0_1 + 3 | 0;
   $37 = Math_fround($27 * Math_fround(.13500000536441803));
   $36 = Math_fround($39 * Math_fround(.11999999731779099));
   $38 = Math_fround($27 * Math_fround(.18000000715255737));
   $55 = ($0_1 + $29 | 0) - 1 | 0;
   $35 = ($1_1 | 0) > 180 ? 2 : 1;
   $56 = $35 << 2;
   $31 = Math_imul($1_1, $35) << 2;
   $41 = $1_1 - 1 | 0;
   $11 = Math_fround($41 | 0);
   $57 = ($1_1 | 0) <= 0;
   $32 = -1;
   while (1) {
    block22 : {
     block21 : {
      block18 : {
       $42 = ($32 | 0) < 0;
       $4 = $42 ? $6 : $8;
       if (!($4 <= Math_fround(1.0))) {
        break block18
       }
       if (!($4 >= Math_fround(0.0))) {
        break block18
       }
       $10 = $42 ? $5 : $7;
       if (!($10 >= Math_fround(0.0))) {
        break block18
       }
       if (!($10 <= Math_fround(1.0))) {
        break block18
       }
       $4 = Math_fround($4 * $34);
       block20 : {
        if (Math_fround(Math_abs($4)) < Math_fround(2147483648.0)) {
         $23 = ~~$4;
         break block20;
        }
        $23 = -2147483648;
       }
       $4 = Math_fround($10 * $11);
       if (!(Math_fround(Math_abs($4)) < Math_fround(2147483648.0))) {
        break block21
       }
       $13 = ~~$4;
       break block22;
      }
      $4 = Math_fround(Math_fround(Math_fround($32 | 0) * Math_fround(.20499999821186066)) + $3);
      $28 = $4 < Math_fround(.11999999731779099) ? Math_fround(.11999999731779099) : $4 > Math_fround(.8799999952316284) ? Math_fround(.8799999952316284) : $4;
      $4 = Math_fround($28 * $11);
      block24 : {
       if (Math_fround(Math_abs($4)) < Math_fround(2147483648.0)) {
        $13 = ~~$4;
        break block24;
       }
       $13 = -2147483648;
      }
      if (($19 | 0) >= ($44 | 0)) {
       $23 = $25;
       break block22;
      }
      $4 = Math_fround(-1.0e5);
      $16 = $33;
      $18 = $50;
      $15 = $53;
      $22 = $51;
      $0_1 = $52;
      $20 = $19;
      $23 = $25;
      while (1) {
       if (($19 | 0) < ($43 | 0)) {
        $10 = Math_fround(Math_fround(Math_fround(Math_fround($20 | 0) / $39) - $21) / Math_fround(.09200000017881393));
        $30 = Math_fround($10 * $10);
        $12 = 0;
        $14 = $19;
        while (1) {
         $10 = Math_fround(Math_fround(Math_fround(Math_fround($14 | 0) / $27) - $28) * Math_fround(8.0));
         $10 = Math_fround(Math_fround($10 * $10) + $30);
         block27 : {
          if ($10 > Math_fround(1.0)) {
           break block27
          }
          $17 = $12 + $15 | 0;
          if (HEAPU8[$17 + 3 | 0] < 220) {
           break block27
          }
          $24 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563)))) * Math_fround(-1.3200000524520874));
          $17 = $0_1 + $12 | 0;
          $26 = Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))));
          $17 = $12 + $22 | 0;
          $26 = Math_fround(Math_fround(Math_fround($26 + Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))))) * Math_fround(.5)) * Math_fround(.6499999761581421));
          $17 = $12 + $18 | 0;
          $40 = Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))));
          $17 = $12 + $16 | 0;
          $10 = Math_fround(Math_fround($10 * Math_fround(-38.0)) + Math_fround($24 + Math_fround($26 + Math_fround(Math_fround(Math_fround($40 + Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))))) * Math_fround(.5)) * Math_fround(.3499999940395355)))));
          if (!($10 > $4)) {
           break block27
          }
          $23 = $20;
          $13 = $14;
          $4 = $10;
         }
         $12 = $12 + $56 | 0;
         $14 = $14 + $35 | 0;
         if (($43 | 0) > ($14 | 0)) {
          continue
         }
         break;
        };
       }
       $16 = $16 + $31 | 0;
       $18 = $18 + $31 | 0;
       $15 = $15 + $31 | 0;
       $22 = $22 + $31 | 0;
       $0_1 = $0_1 + $31 | 0;
       $20 = $20 + $35 | 0;
       if (($44 | 0) > ($20 | 0)) {
        continue
       }
       break;
      };
      break block22;
     }
     $13 = -2147483648;
    }
    $10 = HEAPF32[((Math_imul($1_1, $23) << 2) + $9 | 0) + ($13 << 2) >> 2];
    $0_1 = 0;
    $17 = 0 - $13 | 0;
    $28 = Math_fround(Math_fround($32 | 0) * Math_fround(-.36000001430511475));
    $20 = $9;
    $18 = $55;
    $22 = $54;
    while (1) {
     $13 = 0;
     block28 : {
      if ($57) {
       break block28
      }
      $12 = $22;
      while (1) {
       if (HEAPU8[$12 | 0]) {
        break block28
       }
       $12 = $12 + 4 | 0;
       $13 = $13 + 1 | 0;
       if (($13 | 0) != ($1_1 | 0)) {
        continue
       }
       break;
      };
      $13 = $1_1;
     }
     $15 = ($13 | 0) < ($41 | 0) ? $13 : $41;
     $16 = $15 + 1 | 0;
     $12 = $18;
     $14 = $1_1;
     block30 : {
      while (1) {
       $14 = $14 - 1 | 0;
       if (($13 | 0) >= ($14 | 0)) {
        $14 = $15;
        break block30;
       }
       $58 = HEAPU8[$12 | 0];
       $12 = $12 - 4 | 0;
       if (!$58) {
        continue
       }
       break;
      };
      $16 = $14 + 1 | 0;
     }
     if (($13 | 0) < ($16 | 0)) {
      $15 = $13 + $17 | 0;
      $14 = $14 - $13 | 0;
      $16 = $16 - $13 | 0;
      $13 = ($13 << 2) + $20 | 0;
      $12 = 0;
      $4 = Math_fround(Math_fround($0_1 - $23 | 0) / $36);
      $30 = Math_fround(Math_fround(-$4) * $4);
      while (1) {
       $4 = Math_fround(Math_fround((($12 | 0) < ($14 | 0) ? $12 : $14) | 0) / $37);
       $4 = $4 < Math_fround(0.0) ? Math_fround(0.0) : $4 > Math_fround(1.0) ? Math_fround(1.0) : $4;
       $24 = Math_fround(Math_fround($4 * $4) * Math_fround(Math_fround(3.0) - Math_fround($4 + $4)));
       $26 = Math_fround($12 + $15 | 0);
       $4 = Math_fround($26 / $38);
       $4 = Math_fround(Math_fround($30 + Math_fround(Math_fround(1.0) - Math_fround($4 * $4))) / Math_fround(.7599999904632568));
       $4 = $4 < Math_fround(0.0) ? Math_fround(0.0) : $4 > Math_fround(1.0) ? Math_fround(1.0) : $4;
       $24 = Math_fround($24 * Math_fround(Math_fround($4 * $4) * Math_fround(Math_fround(3.0) - Math_fround($4 + $4))));
       $4 = HEAPF32[$13 >> 2];
       HEAPF32[$13 >> 2] = Math_fround(Math_fround($24 * Math_fround(Math_fround($10 + ($5 >= Math_fround(0.0) ? Math_fround($28 * $26) : Math_fround(0.0))) - $4)) * Math_fround(.8799999952316284)) + $4;
       $13 = $13 + 4 | 0;
       $14 = $14 - 1 | 0;
       $12 = $12 + 1 | 0;
       if (($16 | 0) != ($12 | 0)) {
        continue
       }
       break;
      };
     }
     $20 = $20 + $29 | 0;
     $18 = $18 + $29 | 0;
     $22 = $22 + $29 | 0;
     $0_1 = $0_1 + 1 | 0;
     if (($2_1 | 0) != ($0_1 | 0)) {
      continue
     }
     break;
    };
    $32 = $32 + 2 | 0;
    if ($42) {
     continue
    }
    break;
   };
  }
 }
 
 function $1($0_1, $1_1, $2_1, $3, $4, $5, $6, $7) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3 = $3 | 0;
  $4 = Math_fround($4);
  $5 = Math_fround($5);
  $6 = Math_fround($6);
  $7 = $7 | 0;
  var $8 = 0, $9 = 0, $10 = Math_fround(0), $11 = 0, $12 = 0, $13 = Math_fround(0), $14 = 0, $15 = Math_fround(0), $16 = 0, $17 = 0, $18 = 0, $19 = 0, $20 = Math_fround(0), $21 = Math_fround(0), $22 = 0, $23 = Math_fround(0), $24 = Math_fround(0), $25 = Math_fround(0), $26 = 0, $27 = Math_fround(0), $28 = 0, $29 = 0, $30 = 0, $31 = Math_fround(0), $32 = Math_fround(0), $33 = 0, $34 = 0, $35 = Math_fround(0), $36 = 0, $37 = Math_fround(0), $38 = 0, $39 = Math_fround(0), $40 = 0, $41 = 0, $42 = 0, $43 = 0, $44 = 0, $45 = 0, $46 = 0, $47 = Math_fround(0), $48 = 0, $49 = Math_fround(0), $50 = 0, $51 = Math_fround(0), $52 = Math_fround(0), $53 = Math_fround(0), $54 = Math_fround(0);
  $8 = global$0 - 11648 | 0;
  global$0 = $8;
  block : {
   if ($2_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   if ($3 - 385 >>> 0 < 4294966913) {
    break block
   }
   $14 = $2_1 + 7 >>> 3 | 0;
   $22 = ($14 << 1) + $2_1 | 0;
   $41 = $6 >= Math_fround(0.0);
   if ($41) {
    $11 = Math_imul($3, $22);
    while (1) {
     HEAP32[$9 - -1048576 >> 2] = -859915232;
     $12 = $7 + $9 | 0;
     HEAP8[$12 | 0] = 0;
     HEAP8[$12 + 1 | 0] = 0;
     HEAP8[$12 + 2 | 0] = 0;
     HEAP8[$12 + 3 | 0] = 0;
     $9 = $9 + 4 | 0;
     $11 = $11 - 1 | 0;
     if ($11) {
      continue
     }
     break;
    };
    if (($22 | 0) > 0) {
     $11 = $8 + 128 | 0;
     $12 = 0;
     while (1) {
      $9 = 0;
      while (1) {
       HEAP8[$9 + $11 | 0] = 0;
       $9 = $9 + 1 | 0;
       if (($9 | 0) != 4) {
        continue
       }
       break;
      };
      $9 = $12 << 2;
      HEAP32[$9 + ($8 + 5888 | 0) >> 2] = 0;
      HEAP32[$9 + ($8 + 7808 | 0) >> 2] = 0;
      $11 = $11 + 4 | 0;
      $12 = $12 + 1 | 0;
      if (($12 | 0) != ($22 | 0)) {
       continue
      }
      break;
     };
    }
    if (($3 | 0) <= 0) {
     break block
    }
   }
   $23 = $41 ? Math_fround(Math_fround($2_1 >>> 0) * Math_fround(2.200000047683716)) : Math_fround(0.0);
   $10 = Math_fround(Math_fround(Math_abs($4)) * Math_fround(2.5));
   $49 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
   $45 = ($22 | 0) <= 0;
   $50 = $45 | !$41;
   $43 = $22 << 2;
   $46 = $2_1 << 2;
   $42 = $0_1 + 3 | 0;
   $24 = Math_fround(Math_fround($2_1 - 1 >>> 0) * Math_fround(.5));
   $37 = Math_fround($24 + Math_fround($14 >>> 0));
   $47 = Math_fround($6 * Math_fround($3 - 1 >>> 0));
   $25 = Math_fround(-$4);
   $44 = $1_1;
   while (1) {
    $30 = $41 ? $8 + 2048 | 0 : Math_imul($38, $43) + $7 | 0;
    if (!$45) {
     $9 = $8 + 9728 | 0;
     $11 = $30;
     $12 = $22;
     while (1) {
      HEAP8[$11 | 0] = 0;
      HEAP8[$11 + 1 | 0] = 0;
      HEAP8[$11 + 2 | 0] = 0;
      HEAP8[$11 + 3 | 0] = 0;
      HEAP32[$9 >> 2] = -859915232;
      $11 = $11 + 4 | 0;
      $9 = $9 + 4 | 0;
      $12 = $12 - 1 | 0;
      if ($12) {
       continue
      }
      break;
     };
    }
    block4 : {
     if (($2_1 | 0) <= 0) {
      break block4
     }
     $12 = Math_imul($2_1, $38) << 2;
     $26 = $12 + $0_1 | 0;
     $33 = $1_1 + $12 | 0;
     $12 = 0;
     while (1) {
      $14 = $12 + 1 | 0;
      $14 = ($2_1 | 0) > ($14 | 0) ? $2_1 : $14;
      $9 = ($12 << 2) + $42 | 0;
      while (1) {
       block6 : {
        if (HEAPU8[$9 | 0]) {
         $14 = $12;
         break block6;
        }
        $9 = $9 + 4 | 0;
        $12 = $12 + 1 | 0;
        if (($14 | 0) != ($12 | 0)) {
         continue
        }
       }
       break;
      };
      if (($2_1 | 0) == ($14 | 0)) {
       break block4
      }
      $12 = $14;
      block7 : {
       if (($2_1 | 0) <= ($12 | 0)) {
        break block7
       }
       $9 = ($12 << 2) + $42 | 0;
       while (1) {
        if (!HEAPU8[$9 | 0]) {
         break block7
        }
        $9 = $9 + 4 | 0;
        $12 = $12 + 1 | 0;
        if (($12 | 0) != ($2_1 | 0)) {
         continue
        }
        break;
       };
       $12 = $2_1;
      }
      $6 = Math_fround(Math_fround($12 - $14 | 0) * Math_fround(.5));
      $10 = Math_fround($6 * Math_fround(.10999999940395355));
      $31 = Math_fround($49 * ($10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(9.0) ? Math_fround(9.0) : $10));
      $51 = Math_fround($6 * Math_fround(-.7900000214576721));
      $52 = Math_fround($6 * Math_fround(.5));
      $17 = -1;
      $34 = $12 - 1 | 0;
      $35 = Math_fround($34 | 0);
      $20 = Math_fround($14 | 0);
      while (1) {
       $27 = Math_fround($17 | 0);
       $9 = Math_fround($4 * $27) < Math_fround(0.0);
       $28 = ($17 | 0) < 0;
       $11 = $28 ? $14 : $34;
       $21 = Math_fround($11 | 0);
       $39 = Math_fround($21 - ($9 ? Math_fround($31 * $27) : Math_fround(0.0)));
       $15 = HEAPF32[$33 + ($11 << 2) >> 2];
       $29 = $23 > Math_fround(0.0);
       block9 : {
        if (!$29) {
         $6 = Math_fround($21 - $24);
         $32 = Math_fround(Math_fround($15 * $5) + Math_fround($6 * $25));
         $13 = Math_fround(1.0);
         $10 = Math_fround(1.0);
         break block9;
        }
        $13 = Math_fround(Math_fround(1.0) - Math_fround($15 / $23));
        $6 = Math_fround(Math_fround($21 - $24) * $13);
        $32 = Math_fround(Math_fround($15 * $5) + Math_fround($6 * $25));
        $10 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($32 / $23)));
       }
       HEAPF32[$8 + 120 >> 2] = $39;
       HEAPF32[$8 + 116 >> 2] = $32;
       HEAPF32[$8 + 124 >> 2] = $13 * $10;
       HEAPF32[$8 + 112 >> 2] = Math_fround(Math_fround(Math_fround($6 * $5) + Math_fround($4 * $15)) * $10) + $37;
       $53 = $9 ? $31 : Math_fround(0.0);
       $32 = Math_fround(-$27);
       $11 = 1;
       while (1) {
        $6 = Math_fround(Math_fround($11 >>> 0) * Math_fround(.10000000149011612));
        $10 = Math_fround($6 * Math_fround($52 * $6));
        $13 = Math_fround(Math_fround($32 * Math_fround(Math_fround($6 * Math_fround(1.600000023841858)) + Math_fround(Math_fround($10 * Math_fround(.699999988079071)) + $53))) + $21);
        $54 = $13 < $20 ? $20 : $13 > $35 ? $35 : $13;
        $10 = Math_fround(Math_fround($32 * $10) + $21);
        $27 = Math_fround(Math_fround($51 * $6) + $15);
        block11 : {
         if (!$29) {
          $6 = Math_fround($10 - $24);
          $13 = Math_fround(Math_fround($27 * $5) + Math_fround($6 * $25));
          $39 = Math_fround(1.0);
          $10 = Math_fround(1.0);
          break block11;
         }
         $39 = Math_fround(Math_fround(1.0) - Math_fround($27 / $23));
         $6 = Math_fround($39 * Math_fround($10 - $24));
         $13 = Math_fround(Math_fround($27 * $5) + Math_fround($6 * $25));
         $10 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($13 / $23)));
        }
        $9 = $8 + 104 | 0;
        HEAPF32[$9 >> 2] = $54;
        $16 = $8 + 120 | 0;
        $18 = HEAP32[$16 + 4 >> 2];
        $36 = $8 + 80 | 0;
        $19 = $36 + 8 | 0;
        HEAP32[$19 >> 2] = HEAP32[$16 >> 2];
        HEAP32[$19 + 4 >> 2] = $18;
        HEAPF32[$8 + 108 >> 2] = $39 * $10;
        $18 = HEAP32[$9 + 4 >> 2];
        $40 = $8 - -64 | 0;
        $19 = $40 + 8 | 0;
        HEAP32[$19 >> 2] = HEAP32[$9 >> 2];
        HEAP32[$19 + 4 >> 2] = $18;
        HEAPF32[$8 + 100 >> 2] = $13;
        HEAPF32[$8 + 96 >> 2] = Math_fround(Math_fround(Math_fround($6 * $5) + Math_fround($4 * $27)) * $10) + $37;
        $19 = HEAP32[$8 + 116 >> 2];
        HEAP32[$8 + 80 >> 2] = HEAP32[$8 + 112 >> 2];
        HEAP32[$8 + 84 >> 2] = $19;
        $19 = HEAP32[$8 + 100 >> 2];
        HEAP32[$8 + 64 >> 2] = HEAP32[$8 + 96 >> 2];
        HEAP32[$8 + 68 >> 2] = $19;
        $2($36, $40, $26, $2_1, $22, $8 + 9728 | 0, $8 + 3968 | 0, $30);
        $19 = HEAP32[$9 + 4 >> 2];
        HEAP32[$16 >> 2] = HEAP32[$9 >> 2];
        HEAP32[$16 + 4 >> 2] = $19;
        $19 = HEAP32[$8 + 100 >> 2];
        HEAP32[$8 + 112 >> 2] = HEAP32[$8 + 96 >> 2];
        HEAP32[$8 + 116 >> 2] = $19;
        $11 = $11 + 1 | 0;
        if (($11 | 0) != 7) {
         continue
        }
        break;
       };
       $17 = $17 + 2 | 0;
       if ($28) {
        continue
       }
       break;
      };
      $6 = Math_fround($20 + Math_fround(-.5));
      $11 = $14 << 2;
      $21 = HEAPF32[$11 + $33 >> 2];
      block13 : {
       if (!$29) {
        $15 = Math_fround($6 - $24);
        $13 = Math_fround(Math_fround($21 * $5) + Math_fround($15 * $25));
        $6 = Math_fround(1.0);
        $10 = Math_fround(1.0);
        break block13;
       }
       $10 = Math_fround($6 - $24);
       $6 = Math_fround(Math_fround(1.0) - Math_fround($21 / $23));
       $15 = Math_fround($10 * $6);
       $13 = Math_fround(Math_fround($21 * $5) + Math_fround($15 * $25));
       $10 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($13 / $23)));
      }
      HEAPF32[$8 + 120 >> 2] = $20;
      HEAPF32[$8 + 116 >> 2] = $13;
      HEAPF32[$8 + 124 >> 2] = $6 * $10;
      HEAPF32[$8 + 112 >> 2] = Math_fround(Math_fround(Math_fround($15 * $5) + Math_fround($4 * $21)) * $10) + $37;
      if (($12 | 0) > ($14 | 0)) {
       $19 = $4 > Math_fround(0.0);
       $27 = $19 ? $31 : Math_fround(-$31);
       $32 = Math_fround($31 * Math_fround(3.0));
       $17 = $11 + $44 | 0;
       $28 = ($14 ^ -1) + $12 | 0;
       $11 = 0;
       while (1) {
        $6 = Math_fround($11 + $14 | 0);
        $15 = $6;
        if ($31 > Math_fround(1.0000000474974513e-03)) {
         $10 = Math_fround(Math_fround(($19 ? $11 : $28) | 0) / $32);
         $10 = Math_fround(Math_fround(1.0) - Math_fround($10 * $10));
         $10 = $10 < Math_fround(0.0) ? Math_fround(0.0) : $10 > Math_fround(1.0) ? Math_fround(1.0) : $10;
         $15 = Math_fround(Math_fround($27 * Math_fround(Math_fround($10 * $10) * Math_fround(Math_fround(3.0) - Math_fround($10 + $10)))) + $6);
        }
        $21 = HEAPF32[$17 >> 2];
        block17 : {
         if (!$29) {
          $13 = Math_fround($6 - $24);
          $20 = Math_fround(Math_fround($21 * $5) + Math_fround($13 * $25));
          $6 = Math_fround(1.0);
          $10 = Math_fround(1.0);
          break block17;
         }
         $10 = Math_fround($6 - $24);
         $6 = Math_fround(Math_fround(1.0) - Math_fround($21 / $23));
         $13 = Math_fround($10 * $6);
         $20 = Math_fround(Math_fround($21 * $5) + Math_fround($13 * $25));
         $10 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($20 / $23)));
        }
        HEAPF32[$9 >> 2] = $15;
        $36 = HEAP32[$16 + 4 >> 2];
        $40 = $8 + 48 | 0;
        $18 = $40 + 8 | 0;
        HEAP32[$18 >> 2] = HEAP32[$16 >> 2];
        HEAP32[$18 + 4 >> 2] = $36;
        HEAPF32[$8 + 108 >> 2] = $6 * $10;
        $36 = HEAP32[$9 + 4 >> 2];
        $48 = $8 + 32 | 0;
        $18 = $48 + 8 | 0;
        HEAP32[$18 >> 2] = HEAP32[$9 >> 2];
        HEAP32[$18 + 4 >> 2] = $36;
        HEAPF32[$8 + 100 >> 2] = $20;
        HEAPF32[$8 + 96 >> 2] = Math_fround(Math_fround(Math_fround($13 * $5) + Math_fround($4 * $21)) * $10) + $37;
        $18 = HEAP32[$8 + 116 >> 2];
        HEAP32[$8 + 48 >> 2] = HEAP32[$8 + 112 >> 2];
        HEAP32[$8 + 52 >> 2] = $18;
        $18 = HEAP32[$8 + 100 >> 2];
        HEAP32[$8 + 32 >> 2] = HEAP32[$8 + 96 >> 2];
        HEAP32[$8 + 36 >> 2] = $18;
        $2($40, $48, $26, $2_1, $22, $8 + 9728 | 0, $8 + 3968 | 0, $30);
        $18 = HEAP32[$9 + 4 >> 2];
        HEAP32[$16 >> 2] = HEAP32[$9 >> 2];
        HEAP32[$16 + 4 >> 2] = $18;
        $18 = HEAP32[$8 + 100 >> 2];
        HEAP32[$8 + 112 >> 2] = HEAP32[$8 + 96 >> 2];
        HEAP32[$8 + 116 >> 2] = $18;
        $17 = $17 + 4 | 0;
        $11 = $11 + 1 | 0;
        $28 = $28 - 1 | 0;
        if (($28 | 0) != -1) {
         continue
        }
        break;
       };
      }
      $10 = Math_fround($35 + Math_fround(.5));
      $6 = HEAPF32[$33 + ($34 << 2) >> 2];
      block19 : {
       if (!$29) {
        $15 = Math_fround($10 - $24);
        $13 = Math_fround(Math_fround($6 * $5) + Math_fround($15 * $25));
        $20 = Math_fround(1.0);
        $10 = Math_fround(1.0);
        break block19;
       }
       $20 = Math_fround(Math_fround(1.0) - Math_fround($6 / $23));
       $15 = Math_fround(Math_fround($10 - $24) * $20);
       $13 = Math_fround(Math_fround($6 * $5) + Math_fround($15 * $25));
       $10 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($13 / $23)));
      }
      HEAPF32[$9 >> 2] = $35;
      $11 = HEAP32[$16 + 4 >> 2];
      $17 = $8 + 16 | 0;
      $14 = $17 + 8 | 0;
      HEAP32[$14 >> 2] = HEAP32[$16 >> 2];
      HEAP32[$14 + 4 >> 2] = $11;
      HEAPF32[$8 + 108 >> 2] = $20 * $10;
      $11 = HEAP32[$9 + 4 >> 2];
      $14 = $8 + 8 | 0;
      HEAP32[$14 >> 2] = HEAP32[$9 >> 2];
      HEAP32[$14 + 4 >> 2] = $11;
      HEAPF32[$8 + 100 >> 2] = $13;
      HEAPF32[$8 + 96 >> 2] = Math_fround(Math_fround(Math_fround($15 * $5) + Math_fround($4 * $6)) * $10) + $37;
      $14 = HEAP32[$8 + 116 >> 2];
      HEAP32[$8 + 16 >> 2] = HEAP32[$8 + 112 >> 2];
      HEAP32[$8 + 20 >> 2] = $14;
      $14 = HEAP32[$8 + 100 >> 2];
      HEAP32[$8 >> 2] = HEAP32[$8 + 96 >> 2];
      HEAP32[$8 + 4 >> 2] = $14;
      $2($17, $8, $26, $2_1, $22, $8 + 9728 | 0, $8 + 3968 | 0, $30);
      if (($2_1 | 0) > ($12 | 0)) {
       continue
      }
      break;
     };
    }
    if (!$50) {
     $31 = Math_fround(Math_fround($38 >>> 0) - $47);
     $14 = 0;
     $12 = $8 + 2048 | 0;
     $29 = $8 + 128 | 0;
     $30 = $7;
     while (1) {
      $16 = $14 << 2;
      if (HEAPU8[($16 + ($8 + 2048 | 0) | 0) + 3 | 0]) {
       $13 = Math_fround(Math_fround($31 * HEAPF32[$16 + ($8 + 3968 | 0) >> 2]) + $47);
       $28 = HEAPU8[($16 + ($8 + 128 | 0) | 0) + 3 | 0];
       $15 = $28 ? HEAPF32[$16 + ($8 + 7808 | 0) >> 2] : $13;
       $6 = Math_fround(Math_ceil($13 < $15 ? $13 : $15));
       block24 : {
        if (Math_fround(Math_abs($6)) < Math_fround(2147483648.0)) {
         $9 = ~~$6;
         break block24;
        }
        $9 = -2147483648;
       }
       $6 = Math_fround(Math_floor($13 > $15 ? $13 : $15));
       block26 : {
        if (Math_fround(Math_abs($6)) < Math_fround(2147483648.0)) {
         $11 = ~~$6;
         break block26;
        }
        $11 = -2147483648;
       }
       $26 = ($9 | 0) > ($11 | 0);
       $6 = Math_fround(Math_floor(Math_fround($13 + Math_fround(.5))));
       block28 : {
        if (Math_fround(Math_abs($6)) < Math_fround(2147483648.0)) {
         $17 = ~~$6;
         break block28;
        }
        $17 = -2147483648;
       }
       $9 = $26 ? $17 : $9;
       $34 = $26 ? $17 : $11;
       if (($9 | 0) <= ($34 | 0)) {
        $26 = Math_imul($9, $43) + $30 | 0;
        $33 = $16 + ($8 + 9728 | 0) | 0;
        $19 = $16 + ($8 + 5888 | 0) | 0;
        $20 = Math_fround($13 - $15);
        $35 = Math_fround(Math_abs($20));
        while (1) {
         $17 = $9;
         block30 : {
          if ($9 >>> 0 >= $3 >>> 0) {
           break block30
          }
          $10 = Math_fround(1.0);
          if ($35 > Math_fround(1.0000000474974513e-03)) {
           $6 = Math_fround(Math_fround(Math_fround($9 >>> 0) - $15) / $20);
           $10 = $6 < Math_fround(0.0) ? Math_fround(0.0) : $6 > Math_fround(1.0) ? Math_fround(1.0) : $6;
          }
          block33 : {
           if ($28) {
            $6 = HEAPF32[$19 >> 2];
            $6 = Math_fround(Math_fround(Math_fround(HEAPF32[$33 >> 2] - $6) * $10) + $6);
            break block33;
           }
           $6 = HEAPF32[$33 >> 2];
          }
          $9 = (Math_imul($17, $22) + $14 << 2) - -1048576 | 0;
          if ($6 < HEAPF32[$9 >> 2]) {
           break block30
          }
          HEAPF32[$9 >> 2] = $6;
          $9 = 0;
          while (1) {
           $18 = $9 + $26 | 0;
           $11 = HEAPU8[$9 + $29 | 0];
           $6 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$9 + $12 | 0] - $11 | 0) * $10) + Math_fround($11 >>> 0)) + Math_fround(.5));
           block35 : {
            if ($6 < Math_fround(4294967296.0) & $6 >= Math_fround(0.0)) {
             $11 = ~~$6 >>> 0;
             break block35;
            }
            $11 = 0;
           }
           HEAP8[$18 | 0] = $11;
           $9 = $9 + 1 | 0;
           if (($9 | 0) != 4) {
            continue
           }
           break;
          };
         }
         $26 = $26 + $43 | 0;
         $9 = $17 + 1 | 0;
         if (($17 | 0) != ($34 | 0)) {
          continue
         }
         break;
        };
       }
       HEAPF32[$16 + ($8 + 7808 | 0) >> 2] = $13;
       HEAPF32[$16 + ($8 + 5888 | 0) >> 2] = HEAPF32[$16 + ($8 + 9728 | 0) >> 2];
      }
      $9 = 0;
      while (1) {
       HEAP8[$9 + $29 | 0] = HEAPU8[$9 + $12 | 0];
       $9 = $9 + 1 | 0;
       if (($9 | 0) != 4) {
        continue
       }
       break;
      };
      $29 = $29 + 4 | 0;
      $12 = $12 + 4 | 0;
      $30 = $30 + 4 | 0;
      $14 = $14 + 1 | 0;
      if (($14 | 0) != ($22 | 0)) {
       continue
      }
      break;
     };
    }
    $44 = $44 + $46 | 0;
    $42 = $42 + $46 | 0;
    $38 = $38 + 1 | 0;
    if (($38 | 0) != ($3 | 0)) {
     continue
    }
    break;
   };
  }
  global$0 = $8 + 11648 | 0;
 }
 
 function $2($0_1, $1_1, $2_1, $3, $4, $5, $6, $7) {
  var $8 = 0, $9 = Math_fround(0), $10 = Math_fround(0), $11 = Math_fround(0), $12 = 0, $13 = 0, $14 = Math_fround(0), $15 = 0, $16 = 0, $17 = Math_fround(0), $18 = Math_fround(0), $19 = Math_fround(0), $20 = Math_fround(0), $21 = Math_fround(0), $22 = Math_fround(0), $23 = Math_fround(0), $24 = Math_fround(0);
  $14 = HEAPF32[$0_1 >> 2];
  $10 = HEAPF32[$1_1 >> 2];
  if ($14 > $10) {
   $8 = HEAP32[$1_1 >> 2];
   $12 = HEAP32[$1_1 + 4 >> 2];
   $13 = HEAP32[$0_1 + 4 >> 2];
   HEAP32[$1_1 >> 2] = HEAP32[$0_1 >> 2];
   HEAP32[$1_1 + 4 >> 2] = $13;
   HEAP32[$0_1 >> 2] = $8;
   HEAP32[$0_1 + 4 >> 2] = $12;
   $8 = $1_1 + 8 | 0;
   $13 = HEAP32[$8 >> 2];
   $15 = HEAP32[$8 + 4 >> 2];
   $12 = $0_1 + 8 | 0;
   $16 = HEAP32[$12 + 4 >> 2];
   HEAP32[$8 >> 2] = HEAP32[$12 >> 2];
   HEAP32[$8 + 4 >> 2] = $16;
   HEAP32[$12 >> 2] = $13;
   HEAP32[$12 + 4 >> 2] = $15;
   $10 = HEAPF32[$1_1 >> 2];
   $14 = HEAPF32[$0_1 >> 2];
  }
  $17 = Math_fround($10 - $14);
  block1 : {
   if ($17 < Math_fround(9.999999747378752e-05)) {
    break block1
   }
   $11 = Math_fround($4 | 0);
   $9 = Math_fround(Math_ceil($14));
   $9 = $9 < Math_fround(0.0) ? Math_fround(0.0) : $9 > $11 ? $11 : $9;
   block3 : {
    if (Math_fround(Math_abs($9)) < Math_fround(2147483648.0)) {
     $8 = ~~$9;
     break block3;
    }
    $8 = -2147483648;
   }
   $9 = Math_fround($4 - 1 | 0);
   $10 = Math_fround(Math_floor($10));
   $10 = $10 < Math_fround(-1.0) ? Math_fround(-1.0) : $9 < $10 ? $9 : $10;
   block5 : {
    if (Math_fround(Math_abs($10)) < Math_fround(2147483648.0)) {
     $12 = ~~$10;
     break block5;
    }
    $12 = -2147483648;
   }
   if (($8 | 0) > ($12 | 0)) {
    break block1
   }
   $4 = ($8 << 2) + $7 | 0;
   $18 = HEAPF32[$0_1 + 12 >> 2];
   $22 = Math_fround(HEAPF32[$1_1 + 12 >> 2] - $18);
   $19 = HEAPF32[$0_1 + 8 >> 2];
   $23 = Math_fround(HEAPF32[$1_1 + 8 >> 2] - $19);
   $20 = HEAPF32[$0_1 + 4 >> 2];
   $24 = Math_fround(HEAPF32[$1_1 + 4 >> 2] - $20);
   $10 = Math_fround($3 - 1 | 0);
   while (1) {
    $9 = Math_fround(Math_fround(Math_fround($8 | 0) - $14) / $17);
    $21 = Math_fround(Math_fround($24 * $9) + $20);
    $0_1 = $8;
    $1_1 = $8 << 2;
    $7 = $1_1 + $5 | 0;
    block6 : {
     if ($21 < HEAPF32[$7 >> 2]) {
      break block6
     }
     $11 = Math_fround(Math_fround($23 * $9) + $19);
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $10 < $11 ? $10 : $11;
     block8 : {
      if (Math_fround(Math_abs($11)) < Math_fround(2147483648.0)) {
       $8 = ~~$11;
       break block8;
      }
      $8 = -2147483648;
     }
     $13 = $8 + 1 | 0;
     $13 = ((($3 | 0) > ($13 | 0) ? $13 : $8) << 2) + $2_1 | 0;
     $15 = ($8 << 2) + $2_1 | 0;
     $16 = HEAPU8[$15 + 3 | 0];
     $11 = Math_fround($11 - Math_fround($8 | 0));
     if (Math_fround(Math_fround(Math_fround(HEAPU8[$13 + 3 | 0] - $16 | 0) * $11) + Math_fround($16 >>> 0)) < Math_fround(1.0)) {
      break block6
     }
     HEAPF32[$7 >> 2] = $21;
     HEAPF32[$1_1 + $6 >> 2] = Math_fround($22 * $9) + $18;
     $8 = 0;
     while (1) {
      $7 = $4 + $8 | 0;
      $1_1 = HEAPU8[$8 + $15 | 0];
      $9 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$8 + $13 | 0] - $1_1 | 0) * $11) + Math_fround($1_1 >>> 0)) + Math_fround(.5));
      block10 : {
       if ($9 < Math_fround(4294967296.0) & $9 >= Math_fround(0.0)) {
        $1_1 = ~~$9 >>> 0;
        break block10;
       }
       $1_1 = 0;
      }
      HEAP8[$7 | 0] = $1_1;
      $8 = $8 + 1 | 0;
      if (($8 | 0) != 4) {
       continue
      }
      break;
     };
    }
    $4 = $4 + 4 | 0;
    $8 = $0_1 + 1 | 0;
    if (($0_1 | 0) != ($12 | 0)) {
     continue
    }
    break;
   };
  }
 }
 
 function __wasm_memory_size() {
  return buffer.byteLength / 65536 | 0;
 }
 
 function __wasm_memory_grow(pagesToAdd) {
  pagesToAdd = pagesToAdd | 0;
  var oldPages = __wasm_memory_size() | 0;
  var newPages = oldPages + pagesToAdd | 0;
  if ((oldPages < newPages) && (newPages < 65536)) {
   var newBuffer = new ArrayBuffer(Math_imul(newPages, 65536));
   var newHEAP8 = new Int8Array(newBuffer);
   newHEAP8.set(HEAP8);
   HEAP8 = new Int8Array(newBuffer);
   HEAP16 = new Int16Array(newBuffer);
   HEAP32 = new Int32Array(newBuffer);
   HEAPU8 = new Uint8Array(newBuffer);
   HEAPU16 = new Uint16Array(newBuffer);
   HEAPU32 = new Uint32Array(newBuffer);
   HEAPF32 = new Float32Array(newBuffer);
   HEAPF64 = new Float64Array(newBuffer);
   buffer = newBuffer;
  }
  return oldPages;
 }
 
 return {
  "memory": Object.create(Object.prototype, {
   "grow": {
    "value": __wasm_memory_grow
   }, 
   "buffer": {
    "get": function () {
     return buffer;
    }
    
   }
  }), 
  "cat_photo_depth": $0, 
  "cat_photo_yaw": $1, 
  "__heap_base": {
   get value() {
    return global$1;
   }, 
   set value(_global$1) {
    global$1 = _global$1;
   }
  }
 };
}


return asmFunc({});
};
