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
 function $0($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, $9_1, $10, $11) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = Math_fround($3_1);
  $4_1 = Math_fround($4_1);
  $5_1 = Math_fround($5_1);
  $6_1 = Math_fround($6_1);
  $7_1 = Math_fround($7_1);
  $8_1 = Math_fround($8_1);
  $9_1 = Math_fround($9_1);
  $10 = Math_fround($10);
  $11 = $11 | 0;
  var $12 = Math_fround(0), $13 = 0, $14 = 0, $15 = 0, $16 = 0, $17 = 0, $18 = 0, $19 = 0, $20 = 0, $21 = 0, $22 = 0, $23 = 0, $24 = Math_fround(0), $25 = 0, $26 = Math_fround(0), $27 = Math_fround(0), $28 = Math_fround(0), $29 = Math_fround(0), $30 = Math_fround(0), $31 = 0, $32 = Math_fround(0), $33 = Math_fround(0), $34 = 0, $35 = 0, $36 = 0, $37 = Math_fround(0), $38 = Math_fround(0), $39 = Math_fround(0), $40 = 0, $41 = Math_fround(0), $42 = 0, $43 = 0, $44 = 0, $45 = 0, $46 = Math_fround(0), $47 = Math_fround(0), $48 = Math_fround(0), $49 = Math_fround(0), $50 = Math_fround(0), $51 = Math_fround(0), $52 = Math_fround(0), $53 = 0, $54 = 0, $55 = 0, $56 = 0, $57 = 0, $58 = 0, $59 = 0, $60 = 0, $61 = 0;
  block : {
   if ($1_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   if ($2_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   $26 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
   $41 = $10 < Math_fround(0.0) ? Math_fround(1.0) : Math_fround(Math_fround(($10 > Math_fround(1.0) ? Math_fround(1.0) : $10) * Math_fround(-.6000000238418579)) + Math_fround(1.0));
   $18 = $0_1 + 3 | 0;
   $22 = $11 - 4 | 0;
   $19 = $1_1 << 2;
   $20 = 0 - $19 | 0;
   while (1) {
    $23 = $16 + 1 | 0;
    $13 = $22;
    $14 = $18;
    $15 = 0;
    while (1) {
     block2 : {
      if (!HEAPU8[$14 | 0]) {
       HEAP32[$13 + 4 >> 2] = 0;
       break block2;
      }
      $25 = $15 + 1 | 0;
      $9_1 = Math_fround(($23 >>> 0 > $25 >>> 0 ? $25 : $23) >>> 0);
      block4 : {
       block5 : {
        if ($15) {
         $10 = Math_fround(HEAPF32[$13 >> 2] + Math_fround(1.0));
         $9_1 = $9_1 > $10 ? $10 : $9_1;
         if (!$16) {
          break block4
         }
         $21 = $13 + $20 | 0;
         $10 = Math_fround(HEAPF32[$21 >> 2] + Math_fround(1.414199948310852));
         $29 = Math_fround(HEAPF32[$21 + 4 >> 2] + Math_fround(1.0));
         $9_1 = $9_1 > $29 ? $29 : $9_1;
         if (!($10 < $9_1)) {
          break block5
         }
         $9_1 = $10;
         break block5;
        }
        if (!$16) {
         break block4
        }
        $10 = Math_fround(HEAPF32[($13 + $20 | 0) + 4 >> 2] + Math_fround(1.0));
        $9_1 = $9_1 > $10 ? $10 : $9_1;
       }
       if (($1_1 | 0) <= ($25 | 0)) {
        break block4
       }
       $10 = Math_fround(HEAPF32[($13 + $20 | 0) + 8 >> 2] + Math_fround(1.414199948310852));
       if (!($10 < $9_1)) {
        break block4
       }
       $9_1 = $10;
      }
      HEAPF32[$13 + 4 >> 2] = $9_1;
     }
     $13 = $13 + 4 | 0;
     $14 = $14 + 4 | 0;
     $15 = $15 + 1 | 0;
     if (($15 | 0) != ($1_1 | 0)) {
      continue
     }
     break;
    };
    $22 = $19 + $22 | 0;
    $18 = $18 + $19 | 0;
    $16 = $23;
    if (($16 | 0) != ($2_1 | 0)) {
     continue
    }
    break;
   };
   $23 = 0 - ($1_1 << 2) | 0;
   $16 = ((Math_imul($1_1, $2_1) << 2) + $11 | 0) - 4 | 0;
   $18 = (Math_imul(($2_1 << 2) + 4 | 0, $1_1) + $11 | 0) - 8 | 0;
   $21 = ($1_1 | 0) <= 0;
   $36 = $2_1 - 1 | 0;
   $13 = $36;
   while (1) {
    $22 = $13;
    block6 : {
     if ($21) {
      break block6
     }
     $15 = 1;
     $20 = $13 + 1 | 0;
     $25 = $2_1 - $13 | 0;
     $19 = $18;
     $13 = $16;
     $14 = $1_1;
     while (1) {
      $10 = Math_fround((($15 | 0) < ($25 | 0) ? $15 : $25) | 0);
      $9_1 = HEAPF32[$13 >> 2];
      $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > $10 ? $10 : $9_1;
      block8 : {
       block9 : {
        if (($1_1 | 0) > ($14 | 0)) {
         $10 = Math_fround(HEAPF32[$13 + 4 >> 2] + Math_fround(1.0));
         $9_1 = $9_1 > $10 ? $10 : $9_1;
         if (($2_1 | 0) <= ($20 | 0)) {
          break block8
         }
         $10 = Math_fround(HEAPF32[$19 + 4 >> 2] + Math_fround(1.0));
         $9_1 = $9_1 > $10 ? $10 : $9_1;
         $10 = Math_fround(HEAPF32[$19 + 8 >> 2] + Math_fround(1.414199948310852));
         if (!($9_1 > $10)) {
          break block9
         }
         $9_1 = $10;
         break block9;
        }
        if (($2_1 | 0) <= ($20 | 0)) {
         break block8
        }
        $10 = Math_fround(HEAPF32[$19 + 4 >> 2] + Math_fround(1.0));
        $9_1 = $9_1 > $10 ? $10 : $9_1;
       }
       if (($14 | 0) == 1) {
        HEAPF32[$13 >> 2] = $9_1;
        break block6;
       }
       $10 = Math_fround(HEAPF32[$19 >> 2] + Math_fround(1.414199948310852));
       if (!($10 < $9_1)) {
        break block8
       }
       $9_1 = $10;
      }
      HEAPF32[$13 >> 2] = $9_1;
      $15 = $15 + 1 | 0;
      $19 = $19 - 4 | 0;
      $13 = $13 - 4 | 0;
      $14 = $14 - 1 | 0;
      if ($14 + 1 >>> 0 > 1) {
       continue
      }
      break;
     };
    }
    $18 = $18 + $23 | 0;
    $16 = $16 + $23 | 0;
    $13 = $22 - 1 | 0;
    if (($22 | 0) > 0) {
     continue
    }
    break;
   };
   $9_1 = Math_fround(Math_fround($7_1 - $5_1) * Math_fround(1.2200000286102295));
   $30 = $9_1 < Math_fround(.3499999940395355) ? Math_fround(.3499999940395355) : $9_1 > Math_fround(.6000000238418579) ? Math_fround(.6000000238418579) : $9_1;
   $18 = $26 == Math_fround(1.0) & $41 == Math_fround(1.0);
   $13 = $5_1 >= Math_fround(0.0);
   $14 = $13 & $5_1 < $7_1;
   $32 = $13 ? Math_fround(.03999999910593033) : Math_fround(.0560000017285347);
   $37 = $13 ? Math_fround(.08500000089406967) : Math_fround(.125);
   $22 = $1_1 << 2;
   $33 = Math_fround(Math_fround($6_1 + $8_1) * Math_fround(.5));
   $27 = Math_fround(Math_fround($5_1 + $7_1) * Math_fround(.5));
   $10 = Math_fround($1_1 | 0);
   $29 = Math_fround($2_1 | 0);
   $21 = 0;
   $23 = ($1_1 | 0) <= 0;
   $16 = $11;
   while (1) {
    if (!$23) {
     $9_1 = Math_fround(Math_fround(Math_fround($21 >>> 0) + Math_fround(.5)) / $29);
     $12 = Math_fround(Math_fround($9_1 + Math_fround(-.15000000596046448)) / Math_fround(.25999999046325684));
     $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
     $24 = Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12)));
     $12 = Math_fround(Math_fround(Math_fround(1.159999966621399) - $9_1) / Math_fround(.33000001311302185));
     $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
     $28 = Math_fround($24 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
     $46 = Math_fround(Math_fround($28 * Math_fround(.23999999463558197)) + Math_fround(.11999999731779099));
     $12 = Math_fround(Math_fround(Math_fround(1.1200000047683716) - $9_1) / Math_fround(.2800000011920929));
     $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
     $24 = Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12)));
     $12 = Math_fround(Math_fround(Math_fround($9_1 - $33) + Math_fround(.2800000011920929)) / Math_fround(.27000001072883606));
     $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
     $47 = Math_fround(Math_fround(Math_fround(Math_fround($24 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12)))) * Math_fround(.3199999928474426)) + Math_fround(.15000000596046448)) * Math_fround(.5299999713897705));
     $12 = Math_fround($9_1 - $4_1);
     $9_1 = Math_fround(Math_fround($12 + Math_fround(-.07000000029802322)) / Math_fround(.14000000059604645));
     $9_1 = Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1));
     $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
     $48 = Math_fround(Math_fround($9_1 * $9_1) * Math_fround(Math_fround(3.0) - Math_fround($9_1 + $9_1)));
     $9_1 = Math_fround(Math_fround($12 + Math_fround(.05999999865889549)) / Math_fround(.20000000298023224));
     $9_1 = Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1));
     $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
     $49 = Math_fround(Math_fround($9_1 * $9_1) * Math_fround(Math_fround(3.0) - Math_fround($9_1 + $9_1)));
     $9_1 = Math_fround(Math_fround($12 + Math_fround(-.04500000178813934)) / Math_fround(.20000000298023224));
     $9_1 = Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1));
     $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
     $50 = Math_fround(Math_fround($9_1 * $9_1) * Math_fround(Math_fround(3.0) - Math_fround($9_1 + $9_1)));
     $15 = 0;
     $24 = Math_fround(Math_fround(Math_fround(1.0) - $28) * Math_fround(-.10000000149011612));
     $13 = $16;
     while (1) {
      $38 = Math_fround(Math_fround(Math_fround($15 >>> 0) + Math_fround(.5)) / $10);
      $12 = Math_fround($38 - $3_1);
      $9_1 = Math_fround($12 / Math_fround(.12999999523162842));
      $9_1 = Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1));
      $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
      $28 = Math_fround($49 * Math_fround(Math_fround($9_1 * $9_1) * Math_fround(Math_fround(3.0) - Math_fround($9_1 + $9_1))));
      $9_1 = Math_fround($12 / Math_fround(.30000001192092896));
      $9_1 = Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1));
      $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(0.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
      $39 = Math_fround($50 * Math_fround(Math_fround($9_1 * $9_1) * Math_fround(Math_fround(3.0) - Math_fround($9_1 + $9_1))));
      $9_1 = Math_fround(HEAPF32[$13 >> 2] + Math_fround(-.5));
      $9_1 = Math_fround(Math_fround($9_1 + $9_1) / $10);
      $9_1 = $9_1 < Math_fround(0.0) ? Math_fround(1.0) : Math_fround(Math_fround(1.0) - ($9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1));
      $9_1 = Math_fround($46 * Math_fround(Math_sqrt(Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1)))));
      $51 = Math_fround(Math_fround($32 * $28) * $26);
      block15 : {
       block14 : {
        block13 : {
         if ($14) {
          $12 = Math_fround(Math_fround(Math_fround(Math_abs($12)) + Math_fround(-.10499999672174454)) / Math_fround(.1599999964237213));
          $12 = Math_fround(Math_fround(1.0) - Math_fround($12 * $12));
          $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
          $12 = Math_fround($48 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
          $52 = Math_fround($9_1 * Math_fround(.4699999988079071));
          $9_1 = Math_fround(Math_fround($38 - $27) / $30);
          $9_1 = $9_1 < Math_fround(-1.0) ? Math_fround(-1.0) : $9_1 > Math_fround(1.0) ? Math_fround(1.0) : $9_1;
          $9_1 = Math_fround($52 + Math_fround($47 * Math_fround(Math_sqrt(Math_fround(Math_fround(1.0) - Math_fround($9_1 * $9_1))))));
          if ($26 != Math_fround(1.0)) {
           break block13
          }
          $9_1 = Math_fround(Math_fround($12 * Math_fround(.03099999949336052)) + $9_1);
         }
         if (!$18) {
          break block14
         }
         $9_1 = Math_fround(Math_fround($32 * $28) + Math_fround(Math_fround($37 * $39) + $9_1));
         break block15;
        }
        $9_1 = Math_fround(Math_fround(Math_fround($12 * Math_fround(.03099999949336052)) * $26) + $9_1);
       }
       $9_1 = Math_fround($51 + Math_fround(Math_fround($9_1 * $41) + Math_fround($26 * Math_fround($37 * $39))));
      }
      HEAPF32[$13 >> 2] = Math_fround($24 + $9_1) * $10;
      $13 = $13 + 4 | 0;
      $15 = $15 + 1 | 0;
      if (($15 | 0) != ($1_1 | 0)) {
       continue
      }
      break;
     };
    }
    $16 = $16 + $22 | 0;
    $21 = $21 + 1 | 0;
    if (($21 | 0) != ($2_1 | 0)) {
     continue
    }
    break;
   };
   $9_1 = Math_fround($10 * Math_fround(.03500000014901161));
   $9_1 = $9_1 < Math_fround(1.0) ? Math_fround(1.0) : $9_1 > Math_fround(11.0) ? Math_fround(11.0) : $9_1;
   block17 : {
    if (Math_fround(Math_abs($9_1)) < Math_fround(2147483648.0)) {
     $20 = ~~$9_1;
     break block17;
    }
    $20 = -2147483648;
   }
   $13 = Math_imul($20, $1_1 << 3 | 4);
   $18 = $20 << 2;
   $31 = $1_1 << 2;
   $15 = Math_imul($31 + 8 | 0, $20);
   $14 = Math_imul($20, $31);
   $16 = Math_imul($1_1 + 1 | 0, $20) << 2;
   $4_1 = Math_fround($4_1 + Math_fround(-.17000000178813934));
   $12 = $4_1 < Math_fround(.20000000298023224) ? Math_fround(.20000000298023224) : $4_1 > Math_fround(.6499999761581421) ? Math_fround(.6499999761581421) : $4_1;
   $32 = Math_fround($36 | 0);
   $4_1 = Math_fround($12 * $32);
   block19 : {
    if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
     $25 = ~~$4_1;
     break block19;
    }
    $25 = -2147483648;
   }
   $44 = $1_1 - $20 | 0;
   $45 = $2_1 - $20 | 0;
   $36 = $0_1 + $13 | 0;
   $53 = $0_1 + $18 | 0;
   $54 = $0_1 + $15 | 0;
   $55 = $0_1 + $14 | 0;
   $56 = $0_1 + $16 | 0;
   $57 = $0_1 + 3 | 0;
   $37 = Math_fround($10 * Math_fround(.13500000536441803));
   $28 = Math_fround($29 * Math_fround(.11999999731779099));
   $39 = Math_fround($10 * Math_fround(.18000000715255737));
   $58 = ($0_1 + $31 | 0) - 1 | 0;
   $40 = ($1_1 | 0) > 180 ? 2 : 1;
   $59 = $40 << 2;
   $34 = Math_imul($1_1, $40) << 2;
   $42 = $1_1 - 1 | 0;
   $26 = Math_fround($42 | 0);
   $60 = ($1_1 | 0) <= 0;
   $35 = -1;
   while (1) {
    block24 : {
     block23 : {
      block20 : {
       $43 = ($35 | 0) < 0;
       $4_1 = $43 ? $6_1 : $8_1;
       if (!($4_1 <= Math_fround(1.0))) {
        break block20
       }
       if (!($4_1 >= Math_fround(0.0))) {
        break block20
       }
       $9_1 = $43 ? $5_1 : $7_1;
       if (!($9_1 >= Math_fround(0.0))) {
        break block20
       }
       if (!($9_1 <= Math_fround(1.0))) {
        break block20
       }
       $4_1 = Math_fround($4_1 * $32);
       block22 : {
        if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
         $23 = ~~$4_1;
         break block22;
        }
        $23 = -2147483648;
       }
       $4_1 = Math_fround($9_1 * $26);
       if (!(Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0))) {
        break block23
       }
       $14 = ~~$4_1;
       break block24;
      }
      $4_1 = Math_fround(Math_fround(Math_fround($35 | 0) * Math_fround(.20499999821186066)) + $3_1);
      $30 = $4_1 < Math_fround(.11999999731779099) ? Math_fround(.11999999731779099) : $4_1 > Math_fround(.8799999952316284) ? Math_fround(.8799999952316284) : $4_1;
      $4_1 = Math_fround($30 * $26);
      block26 : {
       if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
        $14 = ~~$4_1;
        break block26;
       }
       $14 = -2147483648;
      }
      if (($20 | 0) >= ($45 | 0)) {
       $23 = $25;
       break block24;
      }
      $4_1 = Math_fround(-1.0e5);
      $21 = $36;
      $18 = $53;
      $19 = $56;
      $22 = $54;
      $0_1 = $55;
      $16 = $20;
      $23 = $25;
      while (1) {
       if (($20 | 0) < ($44 | 0)) {
        $9_1 = Math_fround(Math_fround(Math_fround(Math_fround($16 | 0) / $29) - $12) / Math_fround(.09200000017881393));
        $33 = Math_fround($9_1 * $9_1);
        $13 = 0;
        $15 = $20;
        while (1) {
         $9_1 = Math_fround(Math_fround(Math_fround(Math_fround($15 | 0) / $10) - $30) * Math_fround(8.0));
         $9_1 = Math_fround(Math_fround($9_1 * $9_1) + $33);
         block29 : {
          if ($9_1 > Math_fround(1.0)) {
           break block29
          }
          $17 = $13 + $19 | 0;
          if (HEAPU8[$17 + 3 | 0] < 220) {
           break block29
          }
          $24 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563)))) * Math_fround(-1.3200000524520874));
          $17 = $0_1 + $13 | 0;
          $27 = Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))));
          $17 = $13 + $22 | 0;
          $27 = Math_fround(Math_fround(Math_fround($27 + Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))))) * Math_fround(.5)) * Math_fround(.6499999761581421));
          $17 = $13 + $18 | 0;
          $38 = Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))));
          $17 = $13 + $21 | 0;
          $9_1 = Math_fround(Math_fround($9_1 * Math_fround(-38.0)) + Math_fround($24 + Math_fround($27 + Math_fround(Math_fround(Math_fround($38 + Math_fround(Math_fround(Math_fround(HEAPU8[$17 + 2 | 0]) * Math_fround(.10999999940395355)) + Math_fround(Math_fround(Math_fround(HEAPU8[$17 | 0]) * Math_fround(.30000001192092896)) + Math_fround(Math_fround(HEAPU8[$17 + 1 | 0]) * Math_fround(.5899999737739563))))) * Math_fround(.5)) * Math_fround(.3499999940395355)))));
          if (!($9_1 > $4_1)) {
           break block29
          }
          $23 = $16;
          $14 = $15;
          $4_1 = $9_1;
         }
         $13 = $13 + $59 | 0;
         $15 = $15 + $40 | 0;
         if (($44 | 0) > ($15 | 0)) {
          continue
         }
         break;
        };
       }
       $21 = $21 + $34 | 0;
       $18 = $18 + $34 | 0;
       $19 = $19 + $34 | 0;
       $22 = $22 + $34 | 0;
       $0_1 = $0_1 + $34 | 0;
       $16 = $16 + $40 | 0;
       if (($45 | 0) > ($16 | 0)) {
        continue
       }
       break;
      };
      break block24;
     }
     $14 = -2147483648;
    }
    $9_1 = HEAPF32[((Math_imul($1_1, $23) << 2) + $11 | 0) + ($14 << 2) >> 2];
    $0_1 = 0;
    $17 = 0 - $14 | 0;
    $30 = Math_fround(Math_fround($35 | 0) * Math_fround(-.36000001430511475));
    $16 = $11;
    $18 = $58;
    $22 = $57;
    while (1) {
     $14 = 0;
     block30 : {
      if ($60) {
       break block30
      }
      $13 = $22;
      while (1) {
       if (HEAPU8[$13 | 0]) {
        break block30
       }
       $13 = $13 + 4 | 0;
       $14 = $14 + 1 | 0;
       if (($14 | 0) != ($1_1 | 0)) {
        continue
       }
       break;
      };
      $14 = $1_1;
     }
     $19 = ($14 | 0) < ($42 | 0) ? $14 : $42;
     $21 = $19 + 1 | 0;
     $13 = $18;
     $15 = $1_1;
     block32 : {
      while (1) {
       $15 = $15 - 1 | 0;
       if (($14 | 0) >= ($15 | 0)) {
        $15 = $19;
        break block32;
       }
       $61 = HEAPU8[$13 | 0];
       $13 = $13 - 4 | 0;
       if (!$61) {
        continue
       }
       break;
      };
      $21 = $15 + 1 | 0;
     }
     if (($14 | 0) < ($21 | 0)) {
      $19 = $14 + $17 | 0;
      $15 = $15 - $14 | 0;
      $21 = $21 - $14 | 0;
      $14 = ($14 << 2) + $16 | 0;
      $13 = 0;
      $4_1 = Math_fround(Math_fround($0_1 - $23 | 0) / $28);
      $33 = Math_fround(Math_fround(-$4_1) * $4_1);
      while (1) {
       $4_1 = Math_fround(Math_fround((($13 | 0) < ($15 | 0) ? $13 : $15) | 0) / $37);
       $4_1 = $4_1 < Math_fround(0.0) ? Math_fround(0.0) : $4_1 > Math_fround(1.0) ? Math_fround(1.0) : $4_1;
       $24 = Math_fround(Math_fround($4_1 * $4_1) * Math_fround(Math_fround(3.0) - Math_fround($4_1 + $4_1)));
       $27 = Math_fround($13 + $19 | 0);
       $4_1 = Math_fround($27 / $39);
       $4_1 = Math_fround(Math_fround($33 + Math_fround(Math_fround(1.0) - Math_fround($4_1 * $4_1))) / Math_fround(.7599999904632568));
       $4_1 = $4_1 < Math_fround(0.0) ? Math_fround(0.0) : $4_1 > Math_fround(1.0) ? Math_fround(1.0) : $4_1;
       $24 = Math_fround($24 * Math_fround(Math_fround($4_1 * $4_1) * Math_fround(Math_fround(3.0) - Math_fround($4_1 + $4_1))));
       $4_1 = HEAPF32[$14 >> 2];
       HEAPF32[$14 >> 2] = Math_fround(Math_fround($24 * Math_fround(Math_fround($9_1 + ($5_1 >= Math_fround(0.0) ? Math_fround($41 * Math_fround($30 * $27)) : Math_fround(0.0))) - $4_1)) * Math_fround(.8799999952316284)) + $4_1;
       $14 = $14 + 4 | 0;
       $15 = $15 - 1 | 0;
       $13 = $13 + 1 | 0;
       if (($21 | 0) != ($13 | 0)) {
        continue
       }
       break;
      };
     }
     $16 = $16 + $31 | 0;
     $18 = $18 + $31 | 0;
     $22 = $22 + $31 | 0;
     $0_1 = $0_1 + 1 | 0;
     if (($2_1 | 0) != ($0_1 | 0)) {
      continue
     }
     break;
    };
    $35 = $35 + 2 | 0;
    if ($43) {
     continue
    }
    break;
   };
  }
 }
 
 function $1($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = Math_fround($3_1);
  $4_1 = $4_1 | 0;
  $5_1 = $5_1 | 0;
  $6_1 = $6_1 | 0;
  var $7_1 = Math_fround(0), $8_1 = Math_fround(0), $9_1 = Math_fround(0), $10 = 0, $11 = 0, $12 = 0, $13 = 0, $14 = 0, $15 = 0, $16 = Math_fround(0), $17 = Math_fround(0), $18 = Math_fround(0), $19 = 0, $20 = 0, $21 = 0, $22 = Math_fround(0), $23 = Math_fround(0);
  block : {
   if ($1_1 - 2 >>> 0 > 382) {
    break block
   }
   if ($2_1 - 2 >>> 0 > 382) {
    break block
   }
   if (!$4_1) {
    break block
   }
   if (!($5_1 & 56)) {
    break block
   }
   if (($2_1 | 0) <= 0) {
    break block
   }
   $18 = $3_1 >= Math_fround(0.0) ? $3_1 : Math_fround(.47999998927116394);
   $13 = $1_1 << 2;
   $11 = $0_1 + 3 | 0;
   $14 = $4_1 + 128 | 0;
   $19 = $5_1 & 32;
   $20 = $5_1 & 8;
   $15 = $4_1 - -64 | 0;
   $21 = $5_1 & 16;
   $22 = Math_fround($1_1 >>> 0);
   $23 = Math_fround($2_1 >>> 0);
   while (1) {
    $3_1 = Math_fround(Math_fround(Math_fround(Math_fround(Math_fround(Math_fround($12 >>> 0) + Math_fround(.5)) / $23) - $18) + Math_fround(.24500000476837158)) / Math_fround(.7200000286102295));
    $7_1 = Math_fround($3_1 / Math_fround(.25999999046325684));
    $7_1 = $7_1 < Math_fround(0.0) ? Math_fround(0.0) : $7_1 > Math_fround(1.0) ? Math_fround(1.0) : $7_1;
    $8_1 = Math_fround(Math_fround($7_1 * $7_1) * Math_fround(Math_fround(3.0) - Math_fround($7_1 + $7_1)));
    $7_1 = Math_fround(Math_fround(Math_fround(1.0) - $3_1) / Math_fround(.23999999463558197));
    $7_1 = $7_1 < Math_fround(0.0) ? Math_fround(0.0) : $7_1 > Math_fround(1.0) ? Math_fround(1.0) : $7_1;
    $16 = Math_fround($8_1 * Math_fround(Math_fround($7_1 * $7_1) * Math_fround(Math_fround(3.0) - Math_fround($7_1 + $7_1))));
    if (!($16 <= Math_fround(0.0))) {
     $7_1 = Math_fround(0.0);
     $9_1 = Math_fround(0.0);
     if ($21) {
      $9_1 = $3_1 < Math_fround(0.0) ? Math_fround(0.0) : Math_fround(($3_1 > Math_fround(1.0) ? Math_fround(1.0) : $3_1) * Math_fround(15.0));
      block4 : {
       if (Math_fround(Math_abs($9_1)) < Math_fround(2147483648.0)) {
        $5_1 = ~~$9_1;
        break block4;
       }
       $5_1 = -2147483648;
      }
      $8_1 = HEAPF32[($5_1 << 2) + $15 >> 2];
      $9_1 = Math_fround(Math_fround(Math_fround(HEAPF32[((($5_1 | 0) == 15 ? 15 : $5_1 + 1 | 0) << 2) + $15 >> 2] - $8_1) * Math_fround($9_1 - Math_fround($5_1 | 0))) + $8_1);
      $9_1 = $9_1 >= Math_fround(.7200000286102295) ? ($9_1 <= Math_fround(1.2799999713897705) ? Math_fround($9_1 + Math_fround(-1.0)) : Math_fround(0.0)) : Math_fround(0.0);
     }
     if ($20) {
      $7_1 = $3_1 < Math_fround(0.0) ? Math_fround(0.0) : Math_fround(($3_1 > Math_fround(1.0) ? Math_fround(1.0) : $3_1) * Math_fround(15.0));
      block7 : {
       if (Math_fround(Math_abs($7_1)) < Math_fround(2147483648.0)) {
        $5_1 = ~~$7_1;
        break block7;
       }
       $5_1 = -2147483648;
      }
      $8_1 = HEAPF32[($5_1 << 2) + $4_1 >> 2];
      $7_1 = Math_fround(Math_fround(Math_fround(HEAPF32[((($5_1 | 0) == 15 ? 15 : $5_1 + 1 | 0) << 2) + $4_1 >> 2] - $8_1) * Math_fround($7_1 - Math_fround($5_1 | 0))) + $8_1);
      $7_1 = $7_1 >= Math_fround(.7200000286102295) ? ($7_1 <= Math_fround(1.2799999713897705) ? Math_fround($7_1 + Math_fround(-1.0)) : Math_fround(0.0)) : Math_fround(0.0);
     }
     $8_1 = Math_fround(0.0);
     if ($19) {
      $3_1 = $3_1 < Math_fround(0.0) ? Math_fround(0.0) : Math_fround(($3_1 > Math_fround(1.0) ? Math_fround(1.0) : $3_1) * Math_fround(15.0));
      block10 : {
       if (Math_fround(Math_abs($3_1)) < Math_fround(2147483648.0)) {
        $5_1 = ~~$3_1;
        break block10;
       }
       $5_1 = -2147483648;
      }
      $8_1 = HEAPF32[($5_1 << 2) + $14 >> 2];
      $3_1 = Math_fround(Math_fround(Math_fround(HEAPF32[((($5_1 | 0) == 15 ? 15 : $5_1 + 1 | 0) << 2) + $14 >> 2] - $8_1) * Math_fround($3_1 - Math_fround($5_1 | 0))) + $8_1);
      $8_1 = $3_1 >= Math_fround(.7200000286102295) ? ($3_1 <= Math_fround(1.2799999713897705) ? Math_fround(Math_fround($3_1 + Math_fround(-1.0)) * Math_fround(.17000000178813934)) : Math_fround(0.0)) : Math_fround(0.0);
     }
     $10 = 0;
     $5_1 = $6_1;
     $0_1 = $11;
     while (1) {
      if (HEAPU8[$0_1 | 0] >= 16) {
       $17 = Math_fround(Math_fround(Math_fround(Math_fround($10 >>> 0) + Math_fround(.5)) / $22) + Math_fround(-.5));
       $3_1 = Math_fround(Math_fround(Math_fround(Math_abs($17)) + Math_fround(-.11999999731779099)) / Math_fround(.28999999165534973));
       $3_1 = $3_1 < Math_fround(0.0) ? Math_fround(0.0) : $3_1 > Math_fround(1.0) ? Math_fround(1.0) : $3_1;
       HEAPF32[$5_1 >> 2] = Math_fround(Math_fround(Math_fround($16 * Math_fround(Math_fround($3_1 * $3_1) * Math_fround(Math_fround(3.0) - Math_fround($3_1 + $3_1)))) * Math_fround(Math_fround(($17 > Math_fround(0.0) ? $7_1 : $9_1) * Math_fround(.8299999833106995)) + $8_1)) + Math_fround(1.0)) * HEAPF32[$5_1 >> 2];
      }
      $5_1 = $5_1 + 4 | 0;
      $0_1 = $0_1 + 4 | 0;
      $10 = $10 + 1 | 0;
      if (($10 | 0) != ($1_1 | 0)) {
       continue
      }
      break;
     };
    }
    $6_1 = $6_1 + $13 | 0;
    $11 = $11 + $13 | 0;
    $12 = $12 + 1 | 0;
    if (($12 | 0) != ($2_1 | 0)) {
     continue
    }
    break;
   };
  }
 }
 
 function $2($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, $9_1, $10, $11) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = $3_1 | 0;
  $4_1 = Math_fround($4_1);
  $5_1 = Math_fround($5_1);
  $6_1 = Math_fround($6_1);
  $7_1 = Math_fround($7_1);
  $8_1 = Math_fround($8_1);
  $9_1 = $9_1 | 0;
  $10 = $10 | 0;
  $11 = $11 | 0;
  var $12 = Math_fround(0), $13 = 0, $14 = 0, $15 = Math_fround(0), $16 = 0, $17 = 0, $18 = Math_fround(0), $19 = 0, $20 = Math_fround(0), $21 = Math_fround(0), $22 = 0, $23 = 0, $24 = 0, $25 = 0, $26 = 0, $27 = 0, $28 = Math_fround(0), $29 = Math_fround(0), $30 = Math_fround(0), $31 = Math_fround(0), $32 = Math_fround(0), $33 = Math_fround(0), $34 = 0, $35 = 0, $36 = 0, $37 = Math_fround(0), $38 = 0, $39 = Math_fround(0), $40 = 0, $41 = 0, $42 = Math_fround(0), $43 = Math_fround(0), $44 = 0, $45 = 0, $46 = Math_fround(0), $47 = Math_fround(0), $48 = Math_fround(0), $49 = 0, $50 = Math_fround(0), $51 = Math_fround(0), $52 = Math_fround(0), $53 = 0, $54 = Math_fround(0), $55 = 0, $56 = 0, $57 = Math_fround(0), $58 = 0, $59 = Math_fround(0), $60 = 0, $61 = 0, $62 = 0, $63 = 0, $64 = 0, $65 = 0, $66 = 0, $67 = Math_fround(0), $68 = 0, $69 = 0, $70 = 0, $71 = 0, $72 = Math_fround(0), $73 = Math_fround(0), $74 = Math_fround(0), $75 = Math_fround(0), $76 = 0, $77 = 0, $78 = Math_fround(0), $79 = 0, $80 = 0, $81 = Math_fround(0), $82 = Math_fround(0), $83 = Math_fround(0), $84 = Math_fround(0), $85 = 0, $86 = 0, $87 = 0, $88 = Math_fround(0), $89 = 0, $90 = Math_fround(0), $91 = Math_fround(0), $92 = Math_fround(0), $93 = Math_fround(0), $94 = 0, $95 = 0, $96 = 0, $97 = 0, $98 = Math_fround(0), $99 = Math_fround(0), $100 = Math_fround(0), $101 = 0, $102 = 0, $103 = Math_fround(0), $104 = Math_fround(0), $105 = Math_fround(0), $106 = Math_fround(0);
  $13 = global$0 - 13680 | 0;
  global$0 = $13;
  block : {
   if ($2_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   if ($3_1 - 385 >>> 0 < 4294966913) {
    break block
   }
   $59 = Math_fround(.47999998927116394);
   $52 = $6_1 < Math_fround(0.0) ? ($7_1 != Math_fround(0.0) ? Math_fround(.47999998927116394) : $6_1) : $6_1;
   $22 = $2_1 + 7 >>> 3 | 0;
   $14 = $22 << 1;
   block1 : {
    if (!$9_1) {
     break block1
    }
    if (!(($4_1 > Math_fround(0.0) ? 48 : 40) & $10)) {
     break block1
    }
    $60 = Math_fround(Math_abs($4_1)) > Math_fround(1.0000000474974513e-03);
   }
   $26 = $2_1 + $14 | 0;
   if ($52 >= Math_fround(0.0)) {
    $17 = Math_imul($3_1, $26);
    $14 = 0;
    while (1) {
     HEAP32[$14 - -1048576 >> 2] = -859915232;
     $16 = $11 + $14 | 0;
     HEAP8[$16 | 0] = 0;
     HEAP8[$16 + 1 | 0] = 0;
     HEAP8[$16 + 2 | 0] = 0;
     HEAP8[$16 + 3 | 0] = 0;
     $14 = $14 + 4 | 0;
     $17 = $17 - 1 | 0;
     if ($17) {
      continue
     }
     break;
    };
    if (($26 | 0) > 0) {
     $17 = $13 + 208 | 0;
     while (1) {
      $14 = 0;
      while (1) {
       HEAP8[$14 + $17 | 0] = 0;
       $14 = $14 + 1 | 0;
       if (($14 | 0) != 4) {
        continue
       }
       break;
      };
      $14 = $19 << 2;
      HEAP32[$14 + ($13 + 5968 | 0) >> 2] = 0;
      HEAP32[$14 + ($13 + 7888 | 0) >> 2] = 0;
      $17 = $17 + 4 | 0;
      $19 = $19 + 1 | 0;
      if (($19 | 0) != ($26 | 0)) {
       continue
      }
      break;
     };
    }
    $59 = $52;
    if (($3_1 | 0) <= 0) {
     break block
    }
   }
   $16 = $6_1 >= Math_fround(0.0);
   $29 = Math_fround(Math_fround($2_1 - 1 >>> 0) * Math_fround(.5));
   $6_1 = Math_fround(Math_abs($4_1));
   $12 = Math_fround($6_1 / Math_fround(.3894200026988983));
   $42 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
   $12 = Math_fround($42 * Math_fround(1.350000023841858));
   $12 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
   $18 = Math_fround(Math_fround(3.0) - Math_fround($12 + $12));
   $30 = Math_fround($12 * $12);
   $12 = Math_fround($6_1 / Math_fround(.36000001430511475));
   $12 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
   $39 = Math_fround(Math_fround(3.0) - Math_fround($12 + $12));
   $37 = Math_fround($2_1 >>> 0);
   $31 = $16 ? Math_fround($37 * Math_fround(2.200000047683716)) : Math_fround(0.0);
   $81 = Math_fround($30 * $18);
   $82 = Math_fround($42 * Math_fround(Math_fround($37 * Math_fround(.04100000113248825)) * $42));
   $83 = Math_fround(Math_fround($12 * $12) * $39);
   $12 = Math_fround($6_1 * Math_fround(2.5));
   $84 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
   $12 = Math_fround($37 * Math_fround(.08799999952316284));
   block5 : {
    if (Math_fround(Math_abs($12)) < Math_fround(2147483648.0)) {
     $16 = ~~$12;
     break block5;
    }
    $16 = -2147483648;
   }
   $14 = $4_1 > Math_fround(0.0);
   $34 = $14 ? 1 : -1;
   $85 = Math_imul($16, $34);
   $86 = !$60 & ($10 | 0) != 0 & $6_1 > Math_fround(1.0000000474974513e-03) & ($9_1 | 0) != 0;
   $87 = $14 & !($10 >>> $14 & 8);
   $88 = Math_fround(Math_fround($42 * Math_fround(.6399999856948853)) + Math_fround(.36000001430511475));
   $61 = $26 << 2;
   $70 = $2_1 << 2;
   $53 = $0_1 + 3 | 0;
   $89 = $26 >>> 1 | 0;
   $71 = $9_1 + 49152 | 0;
   $90 = Math_fround($37 * Math_fround(.05999999865889549));
   $72 = Math_fround($37 * Math_fround(.03999999910593033));
   $54 = Math_fround($37 * Math_fround(.2199999988079071));
   $73 = Math_fround($37 * Math_fround(.029999999329447746));
   $62 = $10 & 4;
   $91 = Math_fround($37 * Math_fround(.38999998569488525));
   $92 = Math_fround($37 * Math_fround(.17499999701976776));
   $93 = Math_fround(Math_fround($26 >>> 0) * Math_fround(.08500000089406967));
   $43 = Math_fround($29 + Math_fround($22 >>> 0));
   $94 = 0 - $34 | 0;
   $74 = Math_fround($3_1 - 1 >>> 0);
   $75 = Math_fround($52 * $74);
   $76 = ($14 ? 24576 : 0) + $9_1 | 0;
   $9_1 = 1 << $14;
   $55 = $9_1 & $10;
   $56 = $34 << 2;
   $77 = 0 - $56 | 0;
   $95 = 3 - $56 | 0;
   $96 = ($9_1 | 4) & $10;
   $57 = Math_fround($26 - 1 | 0);
   $97 = Math_imul($34, $34);
   $39 = Math_fround($34 | 0);
   $78 = Math_fround($3_1 >>> 0);
   $30 = Math_fround(-$4_1);
   $63 = ($26 | 0) <= 0;
   $98 = Math_fround(Math_fround(Math_fround(Math_fround(Math_imul($2_1, $34) | 0) * Math_fround(.04100000113248825)) * Math_fround(-$42)) * $42);
   $99 = Math_fround($37 * Math_fround(.06499999761581421));
   $64 = $1_1;
   while (1) {
    $79 = $52 >= Math_fround(0.0);
    $23 = $79 ? $13 + 2128 | 0 : Math_imul($44, $61) + $11 | 0;
    if (!$63) {
     $14 = $13 + 9808 | 0;
     $17 = $13 + 11728 | 0;
     $19 = $23;
     $10 = $26;
     while (1) {
      HEAP32[$14 >> 2] = 0;
      HEAP32[$17 >> 2] = -859915232;
      HEAP8[$19 | 0] = 0;
      HEAP8[$19 + 1 | 0] = 0;
      HEAP8[$19 + 2 | 0] = 0;
      HEAP8[$19 + 3 | 0] = 0;
      $19 = $19 + 4 | 0;
      $17 = $17 + 4 | 0;
      $14 = $14 + 4 | 0;
      $10 = $10 - 1 | 0;
      if ($10) {
       continue
      }
      break;
     };
    }
    block7 : {
     if (($2_1 | 0) <= 0) {
      break block7
     }
     $9_1 = Math_imul($2_1, $44) << 2;
     $65 = $9_1 + $0_1 | 0;
     $46 = Math_fround(Math_fround(Math_fround(Math_fround(Math_fround(Math_fround($44 >>> 0) + Math_fround(.5)) / $78) - $59) + Math_fround(.24500000476837158)) / Math_fround(.7200000286102295));
     $6_1 = Math_fround($46 / Math_fround(.1899999976158142));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
     $6_1 = Math_fround(Math_fround(Math_fround(1.0) - $46) / Math_fround(.17000000178813934));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $100 = Math_fround($81 * Math_fround($15 * Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)))));
     $101 = $23 + 3 | 0;
     $102 = $23 + $95 | 0;
     $40 = $1_1 + $9_1 | 0;
     $22 = 0;
     while (1) {
      $9_1 = $22 + 1 | 0;
      $16 = ($2_1 | 0) > ($9_1 | 0) ? $2_1 : $9_1;
      $14 = ($22 << 2) + $53 | 0;
      while (1) {
       block9 : {
        if (HEAPU8[$14 | 0]) {
         $16 = $22;
         break block9;
        }
        $14 = $14 + 4 | 0;
        $22 = $22 + 1 | 0;
        if (($16 | 0) != ($22 | 0)) {
         continue
        }
       }
       break;
      };
      if (($2_1 | 0) == ($16 | 0)) {
       break block7
      }
      $22 = $16;
      block10 : {
       if (($2_1 | 0) <= ($16 | 0)) {
        break block10
       }
       $14 = ($16 << 2) + $53 | 0;
       while (1) {
        if (!HEAPU8[$14 | 0]) {
         break block10
        }
        $14 = $14 + 4 | 0;
        $22 = $22 + 1 | 0;
        if (($22 | 0) != ($2_1 | 0)) {
         continue
        }
        break;
       };
       $22 = $2_1;
      }
      $27 = -1;
      $49 = $22 - 1 | 0;
      $80 = $49 - $16 | 0;
      $6_1 = Math_fround(Math_fround($80 + 1 | 0) * Math_fround(.5));
      $12 = Math_fround($6_1 * Math_fround(.10999999940395355));
      $20 = Math_fround($84 * ($12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(9.0) ? Math_fround(9.0) : $12));
      $12 = Math_fround(Math_fround(Math_fround(Math_fround($6_1 + $6_1) / $37) + Math_fround(-.4000000059604645)) / Math_fround(.30000001192092896));
      $50 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
      $47 = Math_fround($50 * Math_fround(.6800000071525574));
      $58 = $50 > Math_fround(0.0) & $60;
      $66 = $58 ? $13 + 9808 | 0 : 0;
      $103 = Math_fround($6_1 * Math_fround(-.7900000214576721));
      $104 = Math_fround($6_1 * Math_fround(.5));
      $32 = Math_fround($49 | 0);
      $28 = Math_fround($16 | 0);
      while (1) {
       $12 = Math_fround($27 | 0);
       $9_1 = Math_fround($4_1 * $12) < Math_fround(0.0);
       $24 = ($27 | 0) < 0;
       $10 = $24 ? $16 : $49;
       $33 = Math_fround($10 | 0);
       $51 = Math_fround($33 - ($9_1 ? Math_fround($20 * $12) : Math_fround(0.0)));
       $18 = HEAPF32[($10 << 2) + $40 >> 2];
       $17 = $31 > Math_fround(0.0);
       block12 : {
        if (!$17) {
         $6_1 = Math_fround($33 - $29);
         $48 = Math_fround(Math_fround($18 * $5_1) + Math_fround($6_1 * $30));
         $21 = Math_fround(1.0);
         $15 = Math_fround(1.0);
         break block12;
        }
        $21 = Math_fround(Math_fround(1.0) - Math_fround($18 / $31));
        $6_1 = Math_fround(Math_fround($33 - $29) * $21);
        $48 = Math_fround(Math_fround($18 * $5_1) + Math_fround($6_1 * $30));
        $15 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($48 / $31)));
       }
       HEAPF32[$13 + 184 >> 2] = $51;
       HEAPF32[$13 + 180 >> 2] = $48;
       HEAPF32[$13 + 188 >> 2] = $21 * $15;
       $41 = $9_1 & $58;
       HEAPF32[$13 + 192 >> 2] = $41 ? $47 : Math_fround(0.0);
       HEAPF32[$13 + 176 >> 2] = Math_fround(Math_fround(Math_fround($6_1 * $5_1) + Math_fround($4_1 * $18)) * $15) + $43;
       $105 = $9_1 ? $20 : Math_fround(0.0);
       $48 = Math_fround(-$12);
       $19 = 1;
       while (1) {
        $6_1 = Math_fround(Math_fround($19 >>> 0) * Math_fround(.10000000149011612));
        $12 = Math_fround($6_1 * Math_fround($104 * $6_1));
        $15 = Math_fround(Math_fround($48 * Math_fround(Math_fround($6_1 * Math_fround(1.600000023841858)) + Math_fround(Math_fround($12 * Math_fround(.699999988079071)) + $105))) + $33);
        $106 = $15 < $28 ? $28 : $15 > $32 ? $32 : $15;
        $12 = Math_fround(Math_fround($48 * $12) + $33);
        $15 = Math_fround(Math_fround($103 * $6_1) + $18);
        block14 : {
         if (!$17) {
          $21 = Math_fround($12 - $29);
          $51 = Math_fround(Math_fround($15 * $5_1) + Math_fround($21 * $30));
          $67 = Math_fround(1.0);
          $12 = Math_fround(1.0);
          break block14;
         }
         $67 = Math_fround(Math_fround(1.0) - Math_fround($15 / $31));
         $21 = Math_fround($67 * Math_fround($12 - $29));
         $51 = Math_fround(Math_fround($15 * $5_1) + Math_fround($21 * $30));
         $12 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($51 / $31)));
        }
        $10 = $13 + 144 | 0;
        $9_1 = $10 + 8 | 0;
        HEAPF32[$9_1 >> 2] = $106;
        $14 = $10 + 16 | 0;
        HEAPF32[$14 >> 2] = $41 ? Math_fround($50 * Math_fround(Math_fround($6_1 * Math_fround(.800000011920929)) + Math_fround(.6800000071525574))) : Math_fround(0.0);
        $38 = $13 + 176 | 0;
        $10 = $38 + 8 | 0;
        $25 = HEAP32[$10 + 4 >> 2];
        $45 = $13 + 120 | 0;
        $35 = $45 + 8 | 0;
        HEAP32[$35 >> 2] = HEAP32[$10 >> 2];
        HEAP32[$35 + 4 >> 2] = $25;
        $35 = $38 + 16 | 0;
        HEAP32[$45 + 16 >> 2] = HEAP32[$35 >> 2];
        HEAPF32[$13 + 156 >> 2] = $67 * $12;
        $68 = HEAP32[$9_1 + 4 >> 2];
        $38 = $13 + 96 | 0;
        $25 = $38 + 8 | 0;
        HEAP32[$25 >> 2] = HEAP32[$9_1 >> 2];
        HEAP32[$25 + 4 >> 2] = $68;
        HEAP32[$38 + 16 >> 2] = HEAP32[$14 >> 2];
        HEAPF32[$13 + 148 >> 2] = $51;
        HEAPF32[$13 + 144 >> 2] = Math_fround(Math_fround(Math_fround($21 * $5_1) + Math_fround($4_1 * $15)) * $12) + $43;
        $25 = HEAP32[$13 + 180 >> 2];
        HEAP32[$13 + 120 >> 2] = HEAP32[$13 + 176 >> 2];
        HEAP32[$13 + 124 >> 2] = $25;
        $25 = HEAP32[$13 + 148 >> 2];
        HEAP32[$13 + 96 >> 2] = HEAP32[$13 + 144 >> 2];
        HEAP32[$13 + 100 >> 2] = $25;
        $3($45, $38, $65, $2_1, $26, $13 + 11728 | 0, $13 + 4048 | 0, $66, $23);
        HEAP32[$35 >> 2] = HEAP32[$14 >> 2];
        $25 = HEAP32[$9_1 + 4 >> 2];
        HEAP32[$10 >> 2] = HEAP32[$9_1 >> 2];
        HEAP32[$10 + 4 >> 2] = $25;
        $25 = HEAP32[$13 + 148 >> 2];
        HEAP32[$13 + 176 >> 2] = HEAP32[$13 + 144 >> 2];
        HEAP32[$13 + 180 >> 2] = $25;
        $19 = $19 + 1 | 0;
        if (($19 | 0) != 7) {
         continue
        }
        break;
       };
       $27 = $27 + 2 | 0;
       if ($24) {
        continue
       }
       break;
      };
      $6_1 = Math_fround($28 + Math_fround(-.5));
      $19 = $16 << 2;
      $21 = HEAPF32[$19 + $40 >> 2];
      block16 : {
       if (!$17) {
        $12 = Math_fround($6_1 - $29);
        $18 = Math_fround(Math_fround($21 * $5_1) + Math_fround($12 * $30));
        $6_1 = Math_fround(1.0);
        $15 = Math_fround(1.0);
        break block16;
       }
       $15 = Math_fround($6_1 - $29);
       $6_1 = Math_fround(Math_fround(1.0) - Math_fround($21 / $31));
       $12 = Math_fround($15 * $6_1);
       $18 = Math_fround(Math_fround($21 * $5_1) + Math_fround($12 * $30));
       $15 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($18 / $31)));
      }
      $41 = $4_1 > Math_fround(0.0);
      $25 = $41 ? $16 : $49;
      HEAPF32[$13 + 184 >> 2] = $28;
      HEAPF32[$13 + 180 >> 2] = $18;
      HEAPF32[$13 + 188 >> 2] = $6_1 * $15;
      HEAPF32[$13 + 192 >> 2] = $41 ? ($58 ? $47 : Math_fround(0.0)) : Math_fround(0.0);
      HEAPF32[$13 + 176 >> 2] = Math_fround(Math_fround(Math_fround($12 * $5_1) + Math_fround($4_1 * $21)) * $15) + $43;
      if (($16 | 0) < ($22 | 0)) {
       $33 = $41 ? $20 : Math_fround(-$20);
       $68 = $16 - $25 | 0;
       $50 = Math_fround($20 * Math_fround(3.0));
       $24 = $19 + $64 | 0;
       $27 = ($16 ^ -1) + $22 | 0;
       $19 = 0;
       while (1) {
        $6_1 = Math_fround($16 + $19 | 0);
        $12 = $6_1;
        if ($20 > Math_fround(1.0000000474974513e-03)) {
         $12 = Math_fround(Math_fround(($41 ? $19 : $27) | 0) / $50);
         $12 = Math_fround(Math_fround(1.0) - Math_fround($12 * $12));
         $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
         $12 = Math_fround(Math_fround($33 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12)))) + $6_1);
        }
        $21 = HEAPF32[$24 >> 2];
        block20 : {
         if (!$17) {
          $18 = Math_fround($6_1 - $29);
          $6_1 = Math_fround(Math_fround($21 * $5_1) + Math_fround($18 * $30));
          $28 = Math_fround(1.0);
          $15 = Math_fround(1.0);
          break block20;
         }
         $28 = Math_fround(Math_fround(1.0) - Math_fround($21 / $31));
         $18 = Math_fround(Math_fround($6_1 - $29) * $28);
         $6_1 = Math_fround(Math_fround($21 * $5_1) + Math_fround($18 * $30));
         $15 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($6_1 / $31)));
        }
        HEAPF32[$13 + 152 >> 2] = $12;
        HEAPF32[$13 + 148 >> 2] = $6_1;
        HEAPF32[$13 + 156 >> 2] = $28 * $15;
        HEAPF32[$13 + 144 >> 2] = Math_fround(Math_fround(Math_fround($18 * $5_1) + Math_fround($4_1 * $21)) * $15) + $43;
        if ($58) {
         $6_1 = Math_fround(Math_fround(1.0) - Math_fround(Math_fround(Math_abs(Math_fround($19 + $68 | 0))) / $92));
         $6_1 = Math_fround($47 * ($6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1));
        } else {
         $6_1 = Math_fround(0.0)
        }
        HEAPF32[$14 >> 2] = $6_1;
        $69 = HEAP32[$10 + 4 >> 2];
        $45 = $13 + 72 | 0;
        $36 = $45 + 8 | 0;
        HEAP32[$36 >> 2] = HEAP32[$10 >> 2];
        HEAP32[$36 + 4 >> 2] = $69;
        HEAP32[$45 + 16 >> 2] = HEAP32[$35 >> 2];
        $69 = HEAP32[$9_1 + 4 >> 2];
        $38 = $13 + 48 | 0;
        $36 = $38 + 8 | 0;
        HEAP32[$36 >> 2] = HEAP32[$9_1 >> 2];
        HEAP32[$36 + 4 >> 2] = $69;
        HEAP32[$38 + 16 >> 2] = HEAP32[$14 >> 2];
        $36 = HEAP32[$13 + 180 >> 2];
        HEAP32[$13 + 72 >> 2] = HEAP32[$13 + 176 >> 2];
        HEAP32[$13 + 76 >> 2] = $36;
        $36 = HEAP32[$13 + 148 >> 2];
        HEAP32[$13 + 48 >> 2] = HEAP32[$13 + 144 >> 2];
        HEAP32[$13 + 52 >> 2] = $36;
        $3($45, $38, $65, $2_1, $26, $13 + 11728 | 0, $13 + 4048 | 0, $66, $23);
        HEAP32[$35 >> 2] = HEAP32[$14 >> 2];
        $36 = HEAP32[$9_1 + 4 >> 2];
        HEAP32[$10 >> 2] = HEAP32[$9_1 >> 2];
        HEAP32[$10 + 4 >> 2] = $36;
        $36 = HEAP32[$13 + 148 >> 2];
        HEAP32[$13 + 176 >> 2] = HEAP32[$13 + 144 >> 2];
        HEAP32[$13 + 180 >> 2] = $36;
        $24 = $24 + 4 | 0;
        $19 = $19 + 1 | 0;
        $27 = $27 - 1 | 0;
        if (($27 | 0) != -1) {
         continue
        }
        break;
       };
      }
      $6_1 = Math_fround($32 + Math_fround(.5));
      $20 = HEAPF32[($49 << 2) + $40 >> 2];
      block23 : {
       if (!$17) {
        $12 = Math_fround($6_1 - $29);
        $18 = Math_fround(Math_fround($20 * $5_1) + Math_fround($12 * $30));
        $6_1 = Math_fround(1.0);
        $15 = Math_fround(1.0);
        break block23;
       }
       $15 = Math_fround($6_1 - $29);
       $6_1 = Math_fround(Math_fround(1.0) - Math_fround($20 / $31));
       $12 = Math_fround($15 * $6_1);
       $18 = Math_fround(Math_fround($20 * $5_1) + Math_fround($12 * $30));
       $15 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($18 / $31)));
      }
      HEAPF32[$9_1 >> 2] = $32;
      HEAPF32[$14 >> 2] = HEAPF32[$35 >> 2];
      $19 = HEAP32[$10 + 4 >> 2];
      $24 = $13 + 24 | 0;
      $16 = $24 + 8 | 0;
      HEAP32[$16 >> 2] = HEAP32[$10 >> 2];
      HEAP32[$16 + 4 >> 2] = $19;
      HEAP32[$24 + 16 >> 2] = HEAP32[$35 >> 2];
      HEAPF32[$13 + 156 >> 2] = $6_1 * $15;
      $16 = HEAP32[$9_1 + 4 >> 2];
      $10 = $13 + 8 | 0;
      HEAP32[$10 >> 2] = HEAP32[$9_1 >> 2];
      HEAP32[$10 + 4 >> 2] = $16;
      HEAP32[$13 + 16 >> 2] = HEAP32[$14 >> 2];
      HEAPF32[$13 + 148 >> 2] = $18;
      HEAPF32[$13 + 144 >> 2] = Math_fround(Math_fround(Math_fround($12 * $5_1) + Math_fround($4_1 * $20)) * $15) + $43;
      $9_1 = HEAP32[$13 + 180 >> 2];
      HEAP32[$13 + 24 >> 2] = HEAP32[$13 + 176 >> 2];
      HEAP32[$13 + 28 >> 2] = $9_1;
      $9_1 = HEAP32[$13 + 148 >> 2];
      HEAP32[$13 >> 2] = HEAP32[$13 + 144 >> 2];
      HEAP32[$13 + 4 >> 2] = $9_1;
      $3($24, $13, $65, $2_1, $26, $13 + 11728 | 0, $13 + 4048 | 0, $66, $23);
      block24 : {
       if (!$86) {
        break block24
       }
       $6_1 = Math_fround($80 | 0);
       if (!($6_1 > $91)) {
        break block24
       }
       if (!$96) {
        break block24
       }
       $6_1 = Math_fround(Math_fround(Math_fround($6_1 / $37) + Math_fround(-.38999998569488525)) * Math_fround(4.0));
       $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
       $21 = Math_fround($100 * Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1))));
       if ($21 <= Math_fround(0.0)) {
        break block24
       }
       $9_1 = $25 + $85 | 0;
       $6_1 = HEAPF32[($25 << 2) + $40 >> 2];
       $12 = Math_fround($25 | 0);
       block26 : {
        if (!$17) {
         $15 = Math_fround($12 - $29);
         $12 = Math_fround(1.0);
         break block26;
        }
        $15 = Math_fround(Math_fround($12 - $29) * Math_fround(Math_fround(1.0) - Math_fround($6_1 / $31)));
        $12 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround(Math_fround(Math_fround($6_1 * $5_1) + Math_fround($15 * $30)) / $31)));
       }
       $20 = Math_fround(Math_fround(Math_fround(Math_fround($15 * $5_1) + Math_fround($4_1 * $6_1)) * $12) + $43);
       $15 = HEAPF32[($9_1 << 2) + $40 >> 2];
       $6_1 = Math_fround($9_1 | 0);
       block28 : {
        if (!$17) {
         $12 = Math_fround($6_1 - $29);
         $6_1 = Math_fround(Math_fround($15 * $5_1) + Math_fround($12 * $30));
         $18 = Math_fround(1.0);
         break block28;
        }
        $12 = Math_fround(Math_fround($6_1 - $29) * Math_fround(Math_fround(1.0) - Math_fround($15 / $31)));
        $6_1 = Math_fround(Math_fround($15 * $5_1) + Math_fround($12 * $30));
        $18 = Math_fround(Math_fround(1.0) / Math_fround(Math_fround(1.0) - Math_fround($6_1 / $31)));
       }
       $15 = Math_fround(Math_fround(Math_fround(Math_fround($12 * $5_1) + Math_fround($4_1 * $15)) * $18) + $43);
       $12 = Math_fround(Math_fround($39 * Math_fround($15 - $20)) + $82);
       $12 = Math_fround(Math_fround($39 * ($12 < $73 ? $73 : $12 > $54 ? $54 : $12)) + $20);
       $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > $57 ? $57 : $12;
       block30 : {
        if (Math_fround(Math_abs($12)) < Math_fround(2147483648.0)) {
         $27 = ~~$12;
         break block30;
        }
        $27 = -2147483648;
       }
       $12 = Math_fround(Math_fround(Math_floor(Math_fround($98 + $20))) - $39);
       $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > $57 ? $57 : $12;
       block32 : {
        if (Math_fround(Math_abs($12)) < Math_fround(2147483648.0)) {
         $19 = ~~$12;
         break block32;
        }
        $19 = -2147483648;
       }
       $9_1 = Math_imul($27 - $19 | 0, $34);
       $10 = $19 << 2;
       $24 = $10 + $101 | 0;
       $17 = $10 + $102 | 0;
       while (1) {
        block33 : {
         $16 = $9_1;
         $14 = $24;
         $10 = $19;
         if ($94 + $10 >>> 0 >= $26 >>> 0) {
          break block33
         }
         $19 = $10 - $34 | 0;
         $24 = $14 + $77 | 0;
         $9_1 = $9_1 + $97 | 0;
         $35 = HEAPU8[$17 | 0];
         $17 = $17 + $77 | 0;
         if ($35) {
          continue
         }
        }
        break;
       };
       block34 : {
        if (($16 | 0) <= 0) {
         break block34
        }
        while (1) {
         if (HEAPU8[$14 | 0]) {
          break block34
         }
         $14 = $14 + $56 | 0;
         $10 = $10 + $34 | 0;
         if ((Math_imul($27 - $10 | 0, $34) | 0) > 0) {
          continue
         }
         break;
        };
       }
       if ($10 >>> 0 >= $26 >>> 0) {
        break block24
       }
       $32 = Math_fround($10 | 0);
       $12 = Math_fround(Math_fround($15 - $32) * $39);
       $28 = Math_fround($88 * ($12 < $72 ? $72 : $12 > $54 ? $54 : $12));
       $9_1 = $23 + ($10 << 2) | 0;
       $33 = Math_fround($99 + $6_1);
       while (1) {
        $6_1 = Math_fround(Math_fround(Math_fround(Math_fround($10 >>> 0) - $32) * $39) / $28);
        if ($6_1 >= Math_fround(1.0)) {
         break block24
        }
        $14 = $10 << 2;
        $16 = HEAPU8[($14 + $23 | 0) + 3 | 0];
        if ($16 >>> 0 >= 180) {
         $12 = $6_1 < Math_fround(0.0) ? Math_fround(1.0) : Math_fround(Math_fround(1.0) - ($6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1));
         $6_1 = Math_fround($42 * $12);
         $12 = Math_fround($12 / Math_fround(.5699999928474426));
         $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
         $15 = Math_fround($21 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
         $12 = Math_fround(Math_fround($16 - 180 >>> 0) / Math_fround(70.0));
         $12 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
         $15 = Math_fround($15 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
         $12 = Math_fround(Math_fround($33 - HEAPF32[$14 + ($13 + 11728 | 0) >> 2]) / $90);
         $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
         $20 = Math_fround($15 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
         block38 : {
          block39 : {
           block37 : {
            if (!$55) {
             $12 = Math_fround(0.0);
             $18 = Math_fround(0.0);
             if ($62) {
              break block37
             }
             break block38;
            }
            $4($76, $41 ? Math_fround(Math_fround(1.0) - $6_1) : $6_1, $46, $13 + 13664 | 0);
            if (!$62) {
             break block39
            }
           }
           $4($71, Math_fround(Math_fround($39 * Math_fround(Math_fround($6_1 * Math_fround(-.3700000047683716)) + Math_fround(.49000000953674316))) + Math_fround(.5)), $46, $13 + 13648 | 0);
           block41 : {
            if ($55) {
             $6_1 = Math_fround(Math_fround($6_1 + Math_fround(-.49000000953674316)) / Math_fround(.4099999964237213));
             $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
             $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
             $12 = Math_fround(Math_fround(Math_fround(Math_fround(1.0) - $15) * HEAPF32[$13 + 13676 >> 2]) / Math_fround(255.0));
             break block41;
            }
            $6_1 = Math_fround($6_1 / Math_fround(.6200000047683716));
            $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
            $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
            $12 = Math_fround(0.0);
           }
           $18 = Math_fround(Math_fround($15 * HEAPF32[$13 + 13660 >> 2]) / Math_fround(255.0));
           break block38;
          }
          $12 = Math_fround(HEAPF32[$13 + 13676 >> 2] / Math_fround(255.0));
          $18 = Math_fround(0.0);
         }
         $15 = Math_fround($20 * $18);
         $20 = Math_fround($20 * $12);
         $17 = 0;
         $14 = $9_1;
         while (1) {
          $47 = Math_fround(HEAPU8[$14 | 0]);
          $6_1 = $47;
          if ($12 > Math_fround(0.0)) {
           $6_1 = Math_fround(Math_fround($20 * Math_fround(HEAPF32[($13 + 13664 | 0) + $17 >> 2] - $6_1)) + $6_1)
          }
          if ($18 > Math_fround(0.0)) {
           $6_1 = Math_fround(Math_fround($15 * Math_fround(HEAPF32[($13 + 13648 | 0) + $17 >> 2] - $47)) + $6_1)
          }
          $6_1 = Math_fround($6_1 + Math_fround(.5));
          $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(255.0) ? Math_fround(255.0) : $6_1;
          block45 : {
           if ($6_1 < Math_fround(4294967296.0) & $6_1 >= Math_fround(0.0)) {
            $16 = ~~$6_1 >>> 0;
            break block45;
           }
           $16 = 0;
          }
          HEAP8[$14 | 0] = $16;
          $14 = $14 + 1 | 0;
          $17 = $17 + 4 | 0;
          if (($17 | 0) != 12) {
           continue
          }
          break;
         };
        }
        $9_1 = $9_1 + $56 | 0;
        $10 = $10 + $34 | 0;
        if ($26 >>> 0 > $10 >>> 0) {
         continue
        }
        break;
       };
      }
      if (($2_1 | 0) > ($22 | 0)) {
       continue
      }
      break;
     };
    }
    block46 : {
     if (!$60) {
      break block46
     }
     if ($63) {
      break block46
     }
     $20 = Math_fround(Math_fround(Math_fround(Math_fround(Math_fround(Math_fround($44 >>> 0) + Math_fround(.5)) / $78) - $59) + Math_fround(.24500000476837158)) / Math_fround(.7200000286102295));
     $6_1 = Math_fround($20 / Math_fround(.18000000715255737));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
     $6_1 = Math_fround(Math_fround(Math_fround(1.0) - $20) / Math_fround(.20999999344348907));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $21 = Math_fround($83 * Math_fround($15 * Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)))));
     if ($21 <= Math_fround(0.0)) {
      break block46
     }
     $10 = 0;
     $9_1 = $23;
     while (1) {
      $14 = $10 << 2;
      $16 = HEAPU8[($14 + $23 | 0) + 3 | 0];
      block47 : {
       if ($16 >>> 0 < 176) {
        break block47
       }
       $12 = HEAPF32[$14 + ($13 + 9808 | 0) >> 2];
       if ($12 <= Math_fround(0.0)) {
        break block47
       }
       $6_1 = Math_fround(Math_fround($16 - 176 >>> 0) / Math_fround(78.0));
       $6_1 = $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
       $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
       $6_1 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
       $12 = Math_fround($6_1 / Math_fround(.4699999988079071));
       $12 = $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
       $32 = Math_fround($21 * Math_fround(Math_fround($12 * $12) * Math_fround(Math_fround(3.0) - Math_fround($12 + $12))));
       $18 = Math_fround(0.0);
       $12 = Math_fround(Math_fround(Math_imul($89 - $10 | 0, $34) | 0) / $93);
       $12 = $12 < Math_fround(0.0) ? Math_fround(0.0) : $12 > Math_fround(1.0) ? Math_fround(1.0) : $12;
       $28 = Math_fround(Math_fround(3.0) - Math_fround($12 + $12));
       $33 = Math_fround($12 * $12);
       $12 = Math_fround(0.0);
       if ($55) {
        $4($76, $87 ? Math_fround(Math_fround(1.0) - $6_1) : $6_1, $20, $13 + 176 | 0);
        $12 = Math_fround(HEAPF32[$13 + 188 >> 2] / Math_fround(255.0));
       }
       $32 = Math_fround($15 * $32);
       $28 = Math_fround($33 * $28);
       if ($62) {
        $15 = Math_fround(Math_fround($6_1 + Math_fround(-.5199999809265137)) / Math_fround(.47999998927116394));
        $4($71, Math_fround(Math_fround($39 * ($15 < Math_fround(0.0) ? Math_fround(.47999998927116394) : Math_fround(Math_fround(($15 > Math_fround(1.0) ? Math_fround(1.0) : $15) * Math_fround(-.38999998569488525)) + Math_fround(.47999998927116394)))) + Math_fround(.5)), $20, $13 + 144 | 0);
        $15 = Math_fround(HEAPF32[$13 + 156 >> 2] / Math_fround(255.0));
        block51 : {
         if ($55) {
          $6_1 = Math_fround(Math_fround($6_1 + Math_fround(-.6349999904632568)) / Math_fround(.28999999165534973));
          $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
          $6_1 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
          break block51;
         }
         $6_1 = Math_fround(Math_fround($6_1 + Math_fround(-.3499999940395355)) / Math_fround(.4300000071525574));
         $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
         $6_1 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
        }
        $18 = Math_fround($15 * $6_1);
       }
       $32 = Math_fround($28 * $32);
       $17 = 0;
       $14 = $9_1;
       while (1) {
        $6_1 = Math_fround(HEAPU8[$14 | 0]);
        $15 = $6_1;
        if ($12 > Math_fround(0.0)) {
         $15 = Math_fround(Math_fround($12 * Math_fround(HEAPF32[($13 + 176 | 0) + $17 >> 2] - $6_1)) + $6_1)
        }
        if ($18 > Math_fround(0.0)) {
         $15 = Math_fround(Math_fround($18 * Math_fround(HEAPF32[($13 + 144 | 0) + $17 >> 2] - $15)) + $15)
        }
        $6_1 = Math_fround(Math_fround(Math_fround($32 * Math_fround($15 - $6_1)) + $6_1) + Math_fround(.5));
        $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(255.0) ? Math_fround(255.0) : $6_1;
        block55 : {
         if ($6_1 < Math_fround(4294967296.0) & $6_1 >= Math_fround(0.0)) {
          $16 = ~~$6_1 >>> 0;
          break block55;
         }
         $16 = 0;
        }
        HEAP8[$14 | 0] = $16;
        $14 = $14 + 1 | 0;
        $17 = $17 + 4 | 0;
        if (($17 | 0) != 12) {
         continue
        }
        break;
       };
      }
      $9_1 = $9_1 + 4 | 0;
      $10 = $10 + 1 | 0;
      if (($26 | 0) != ($10 | 0)) {
       continue
      }
      break;
     };
    }
    block56 : {
     if (!$79) {
      break block56
     }
     if ($63) {
      break block56
     }
     $21 = Math_fround($44 >>> 0);
     $12 = Math_fround($21 / $74);
     $6_1 = Math_fround($12 / Math_fround(.23999999463558197));
     $6_1 = $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $15 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
     $6_1 = Math_fround(Math_fround(Math_fround(1.0) - $12) / Math_fround(.25999999046325684));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $32 = Math_fround($15 * Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1))));
     $28 = Math_fround($8_1 * Math_fround($21 - $75));
     $24 = 0;
     $19 = $13 + 2128 | 0;
     $10 = $13 + 208 | 0;
     $16 = $11;
     while (1) {
      $23 = $24 << 2;
      if (HEAPU8[($23 + ($13 + 2128 | 0) | 0) + 3 | 0]) {
       $12 = HEAPF32[$23 + ($13 + 11728 | 0) >> 2];
       $20 = Math_fround(Math_fround(Math_fround(Math_fround(Math_fround($12 * $7_1) + Math_fround(Math_fround($28 * HEAPF32[$23 + ($13 + 4048 | 0) >> 2]) + $75)) - $21) * $32) + $21);
       $27 = HEAPU8[($23 + ($13 + 208 | 0) | 0) + 3 | 0];
       $18 = $27 ? HEAPF32[$23 + ($13 + 7888 | 0) >> 2] : $20;
       $6_1 = Math_fround(Math_ceil($18 > $20 ? $20 : $18));
       block60 : {
        if (Math_fround(Math_abs($6_1)) < Math_fround(2147483648.0)) {
         $14 = ~~$6_1;
         break block60;
        }
        $14 = -2147483648;
       }
       $6_1 = Math_fround(Math_floor($18 < $20 ? $20 : $18));
       block62 : {
        if (Math_fround(Math_abs($6_1)) < Math_fround(2147483648.0)) {
         $17 = ~~$6_1;
         break block62;
        }
        $17 = -2147483648;
       }
       $22 = ($14 | 0) > ($17 | 0);
       $6_1 = Math_fround(Math_floor(Math_fround($20 + Math_fround(.5))));
       block64 : {
        if (Math_fround(Math_abs($6_1)) < Math_fround(2147483648.0)) {
         $9_1 = ~~$6_1;
         break block64;
        }
        $9_1 = -2147483648;
       }
       $14 = $22 ? $9_1 : $14;
       $40 = $22 ? $9_1 : $17;
       if (($14 | 0) <= ($40 | 0)) {
        $9_1 = Math_imul($14, $61) + $16 | 0;
        $35 = $23 + ($13 + 5968 | 0) | 0;
        $33 = Math_fround($20 - $18);
        $46 = Math_fround(Math_abs($33));
        while (1) {
         $22 = $14;
         block66 : {
          if ($14 >>> 0 >= $3_1 >>> 0) {
           break block66
          }
          $15 = Math_fround(1.0);
          if ($46 > Math_fround(1.0000000474974513e-03)) {
           $6_1 = Math_fround(Math_fround(Math_fround($14 >>> 0) - $18) / $33);
           $15 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
          }
          $6_1 = $12;
          if ($27) {
           $6_1 = HEAPF32[$35 >> 2];
           $6_1 = Math_fround(Math_fround(Math_fround($12 - $6_1) * $15) + $6_1);
          }
          $14 = (Math_imul($22, $26) + $24 << 2) - -1048576 | 0;
          if (HEAPF32[$14 >> 2] > $6_1) {
           break block66
          }
          HEAPF32[$14 >> 2] = $6_1;
          $14 = 0;
          while (1) {
           $25 = $9_1 + $14 | 0;
           $17 = HEAPU8[$10 + $14 | 0];
           $6_1 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$14 + $19 | 0] - $17 | 0) * $15) + Math_fround($17 >>> 0)) + Math_fround(.5));
           block70 : {
            if ($6_1 < Math_fround(4294967296.0) & $6_1 >= Math_fround(0.0)) {
             $17 = ~~$6_1 >>> 0;
             break block70;
            }
            $17 = 0;
           }
           HEAP8[$25 | 0] = $17;
           $14 = $14 + 1 | 0;
           if (($14 | 0) != 4) {
            continue
           }
           break;
          };
         }
         $9_1 = $9_1 + $61 | 0;
         $14 = $22 + 1 | 0;
         if (($22 | 0) != ($40 | 0)) {
          continue
         }
         break;
        };
       }
       HEAPF32[$23 + ($13 + 5968 | 0) >> 2] = $12;
       HEAPF32[$23 + ($13 + 7888 | 0) >> 2] = $20;
      }
      $14 = 0;
      while (1) {
       HEAP8[$10 + $14 | 0] = HEAPU8[$14 + $19 | 0];
       $14 = $14 + 1 | 0;
       if (($14 | 0) != 4) {
        continue
       }
       break;
      };
      $10 = $10 + 4 | 0;
      $19 = $19 + 4 | 0;
      $16 = $16 + 4 | 0;
      $24 = $24 + 1 | 0;
      if (($24 | 0) != ($26 | 0)) {
       continue
      }
      break;
     };
    }
    $64 = $64 + $70 | 0;
    $53 = $53 + $70 | 0;
    $44 = $44 + 1 | 0;
    if (($44 | 0) != ($3_1 | 0)) {
     continue
    }
    break;
   };
  }
  global$0 = $13 + 13680 | 0;
 }
 
 function $3($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1) {
  var $9_1 = 0, $10 = Math_fround(0), $11 = Math_fround(0), $12 = 0, $13 = Math_fround(0), $14 = 0, $15 = Math_fround(0), $16 = 0, $17 = 0, $18 = Math_fround(0), $19 = Math_fround(0), $20 = Math_fround(0), $21 = Math_fround(0), $22 = Math_fround(0), $23 = Math_fround(0), $24 = Math_fround(0), $25 = Math_fround(0), $26 = Math_fround(0), $27 = Math_fround(0);
  $15 = HEAPF32[$0_1 >> 2];
  $10 = HEAPF32[$1_1 >> 2];
  if ($15 > $10) {
   $9_1 = HEAP32[$1_1 >> 2];
   $12 = HEAP32[$1_1 + 4 >> 2];
   $14 = HEAP32[$0_1 + 4 >> 2];
   HEAP32[$1_1 >> 2] = HEAP32[$0_1 >> 2];
   HEAP32[$1_1 + 4 >> 2] = $14;
   HEAP32[$0_1 >> 2] = $9_1;
   HEAP32[$0_1 + 4 >> 2] = $12;
   $9_1 = $1_1 + 8 | 0;
   $14 = HEAP32[$9_1 >> 2];
   $16 = HEAP32[$9_1 + 4 >> 2];
   $12 = $0_1 + 8 | 0;
   $17 = HEAP32[$12 + 4 >> 2];
   HEAP32[$9_1 >> 2] = HEAP32[$12 >> 2];
   HEAP32[$9_1 + 4 >> 2] = $17;
   HEAP32[$12 >> 2] = $14;
   HEAP32[$12 + 4 >> 2] = $16;
   $9_1 = $1_1 + 16 | 0;
   $12 = HEAP32[$9_1 >> 2];
   $14 = $9_1;
   $9_1 = $0_1 + 16 | 0;
   HEAP32[$14 >> 2] = HEAP32[$9_1 >> 2];
   HEAP32[$9_1 >> 2] = $12;
   $10 = HEAPF32[$1_1 >> 2];
   $15 = HEAPF32[$0_1 >> 2];
  }
  $18 = Math_fround($10 - $15);
  block1 : {
   if ($18 < Math_fround(9.999999747378752e-05)) {
    break block1
   }
   $11 = Math_fround($4_1 | 0);
   $13 = Math_fround(Math_ceil($15));
   $13 = $13 < Math_fround(0.0) ? Math_fround(0.0) : $11 < $13 ? $11 : $13;
   block3 : {
    if (Math_fround(Math_abs($13)) < Math_fround(2147483648.0)) {
     $9_1 = ~~$13;
     break block3;
    }
    $9_1 = -2147483648;
   }
   $13 = Math_fround($4_1 - 1 | 0);
   $10 = Math_fround(Math_floor($10));
   $10 = $10 < Math_fround(-1.0) ? Math_fround(-1.0) : $10 > $13 ? $13 : $10;
   block5 : {
    if (Math_fround(Math_abs($10)) < Math_fround(2147483648.0)) {
     $12 = ~~$10;
     break block5;
    }
    $12 = -2147483648;
   }
   if (($9_1 | 0) > ($12 | 0)) {
    break block1
   }
   $4_1 = ($9_1 << 2) + $8_1 | 0;
   $19 = HEAPF32[$0_1 + 12 >> 2];
   $24 = Math_fround(HEAPF32[$1_1 + 12 >> 2] - $19);
   $20 = HEAPF32[$0_1 + 16 >> 2];
   $25 = Math_fround(HEAPF32[$1_1 + 16 >> 2] - $20);
   $21 = HEAPF32[$0_1 + 8 >> 2];
   $26 = Math_fround(HEAPF32[$1_1 + 8 >> 2] - $21);
   $22 = HEAPF32[$0_1 + 4 >> 2];
   $27 = Math_fround(HEAPF32[$1_1 + 4 >> 2] - $22);
   $13 = Math_fround($3_1 - 1 | 0);
   while (1) {
    $10 = Math_fround(Math_fround(Math_fround($9_1 | 0) - $15) / $18);
    $23 = Math_fround(Math_fround($27 * $10) + $22);
    $0_1 = $9_1;
    $1_1 = $9_1 << 2;
    $8_1 = $1_1 + $5_1 | 0;
    block6 : {
     if ($23 < HEAPF32[$8_1 >> 2]) {
      break block6
     }
     $11 = Math_fround(Math_fround($26 * $10) + $21);
     $11 = $11 < Math_fround(0.0) ? Math_fround(0.0) : $11 > $13 ? $13 : $11;
     block8 : {
      if (Math_fround(Math_abs($11)) < Math_fround(2147483648.0)) {
       $9_1 = ~~$11;
       break block8;
      }
      $9_1 = -2147483648;
     }
     $14 = $9_1 + 1 | 0;
     $14 = ((($3_1 | 0) > ($14 | 0) ? $14 : $9_1) << 2) + $2_1 | 0;
     $16 = ($9_1 << 2) + $2_1 | 0;
     $17 = HEAPU8[$16 + 3 | 0];
     $11 = Math_fround($11 - Math_fround($9_1 | 0));
     if (Math_fround(Math_fround(Math_fround(HEAPU8[$14 + 3 | 0] - $17 | 0) * $11) + Math_fround($17 >>> 0)) < Math_fround(1.0)) {
      break block6
     }
     if ($7_1) {
      HEAPF32[$1_1 + $7_1 >> 2] = Math_fround($25 * $10) + $20
     }
     HEAPF32[$8_1 >> 2] = $23;
     HEAPF32[$1_1 + $6_1 >> 2] = Math_fround($24 * $10) + $19;
     $9_1 = 0;
     while (1) {
      $8_1 = $4_1 + $9_1 | 0;
      $1_1 = HEAPU8[$9_1 + $16 | 0];
      $10 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPU8[$9_1 + $14 | 0] - $1_1 | 0) * $11) + Math_fround($1_1 >>> 0)) + Math_fround(.5));
      block11 : {
       if ($10 < Math_fround(4294967296.0) & $10 >= Math_fround(0.0)) {
        $1_1 = ~~$10 >>> 0;
        break block11;
       }
       $1_1 = 0;
      }
      HEAP8[$8_1 | 0] = $1_1;
      $9_1 = $9_1 + 1 | 0;
      if (($9_1 | 0) != 4) {
       continue
      }
      break;
     };
    }
    $4_1 = $4_1 + 4 | 0;
    $9_1 = $0_1 + 1 | 0;
    if (($0_1 | 0) != ($12 | 0)) {
     continue
    }
    break;
   };
  }
 }
 
 function $4($0_1, $1_1, $2_1, $3_1) {
  var $4_1 = 0, $5_1 = 0, $6_1 = Math_fround(0), $7_1 = 0, $8_1 = 0, $9_1 = 0, $10 = 0, $11 = Math_fround(0);
  $2_1 = $2_1 < Math_fround(0.0) ? Math_fround(0.0) : Math_fround(($2_1 > Math_fround(1.0) ? Math_fround(1.0) : $2_1) * Math_fround(95.0));
  block1 : {
   if (Math_fround(Math_abs($2_1)) < Math_fround(2147483648.0)) {
    $5_1 = ~~$2_1;
    break block1;
   }
   $5_1 = -2147483648;
  }
  $6_1 = Math_fround($5_1 | 0);
  $1_1 = $1_1 < Math_fround(0.0) ? Math_fround(0.0) : Math_fround(($1_1 > Math_fround(1.0) ? Math_fround(1.0) : $1_1) * Math_fround(63.0));
  block3 : {
   if (Math_fround(Math_abs($1_1)) < Math_fround(2147483648.0)) {
    $4_1 = ~~$1_1;
    break block3;
   }
   $4_1 = -2147483648;
  }
  $2_1 = Math_fround($2_1 - $6_1);
  $1_1 = Math_fround($1_1 - Math_fround($4_1 | 0));
  $8_1 = (($4_1 | 0) < 63) << 2;
  $7_1 = (($5_1 | 0) < 95) << 8;
  $10 = $8_1 | $7_1;
  $4_1 = $4_1 << 2;
  $5_1 = $5_1 << 8;
  $9_1 = $4_1 + ($5_1 + $0_1 | 0) | 0;
  $7_1 = ($4_1 + ($5_1 + $7_1 | 0) | 0) + $0_1 | 0;
  $5_1 = ($4_1 + ($5_1 | $8_1) | 0) + $0_1 | 0;
  $0_1 = 0;
  while (1) {
   $4_1 = HEAPU8[$0_1 + $7_1 | 0];
   $11 = Math_fround(Math_fround($1_1 * Math_fround(HEAPU8[$9_1 + ($0_1 | $10) | 0] - $4_1 | 0)) + Math_fround($4_1 >>> 0));
   $4_1 = HEAPU8[$0_1 + $9_1 | 0];
   $6_1 = Math_fround(Math_fround($1_1 * Math_fround(HEAPU8[$0_1 + $5_1 | 0] - $4_1 | 0)) + Math_fround($4_1 >>> 0));
   HEAPF32[$3_1 >> 2] = Math_fround($2_1 * Math_fround($11 - $6_1)) + $6_1;
   $3_1 = $3_1 + 4 | 0;
   $0_1 = $0_1 + 1 | 0;
   if (($0_1 | 0) != 4) {
    continue
   }
   break;
  };
 }
 
 function $5($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, $9_1) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = Math_fround($3_1);
  $4_1 = Math_fround($4_1);
  $5_1 = Math_fround($5_1);
  $6_1 = Math_fround($6_1);
  $7_1 = Math_fround($7_1);
  $8_1 = Math_fround($8_1);
  $9_1 = $9_1 | 0;
  $0($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, Math_fround(1.0), Math_fround(0.0), $9_1);
 }
 
 function $6($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, $9_1) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = $3_1 | 0;
  $4_1 = Math_fround($4_1);
  $5_1 = Math_fround($5_1);
  $6_1 = Math_fround($6_1);
  $7_1 = Math_fround($7_1);
  $8_1 = Math_fround($8_1);
  $9_1 = $9_1 | 0;
  $2($0_1, $1_1, $2_1, $3_1, $4_1, $5_1, $6_1, $7_1, $8_1, 0, 0, $9_1);
 }
 
 function $7($0_1, $1_1) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  var $2_1 = 0, $3_1 = Math_fround(0), $4_1 = Math_fround(0), $5_1 = Math_fround(0), $6_1 = 0, $7_1 = Math_fround(0), $8_1 = Math_fround(0), $9_1 = Math_fround(0), $10 = Math_fround(0), $11 = Math_fround(0), $12 = Math_fround(0);
  block : {
   while (1) {
    if (!(Math_fround(Math_abs(HEAPF32[$0_1 + $2_1 >> 2])) <= Math_fround(400.0))) {
     break block
    }
    $2_1 = $2_1 + 4 | 0;
    if (($2_1 | 0) != 128) {
     continue
    }
    break;
   };
   $2_1 = -6;
   while (1) {
    $3_1 = HEAPF32[$0_1 + 4 >> 2];
    $9_1 = HEAPF32[$0_1 + 12 >> 2];
    $5_1 = $3_1 > $9_1 ? $3_1 : $9_1;
    $7_1 = $7_1 > $5_1 ? $7_1 : $5_1;
    $5_1 = HEAPF32[$0_1 >> 2];
    $10 = HEAPF32[$0_1 + 8 >> 2];
    $12 = $5_1 > $10 ? $5_1 : $10;
    $8_1 = $8_1 > $12 ? $8_1 : $12;
    $3_1 = $3_1 < $9_1 ? $3_1 : $9_1;
    $4_1 = $4_1 < $3_1 ? $4_1 : $3_1;
    $3_1 = $5_1 < $10 ? $5_1 : $10;
    $11 = $3_1 > $11 ? $11 : $3_1;
    $0_1 = $0_1 + 24 | 0;
    $2_1 = $2_1 + 6 | 0;
    if ($2_1 >>> 0 < 24) {
     continue
    }
    break;
   };
   $4_1 = Math_fround(Math_floor($4_1));
   block2 : {
    if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
     $0_1 = ~~$4_1;
     break block2;
    }
    $0_1 = -2147483648;
   }
   HEAP32[$1_1 + 4 >> 2] = $0_1 - 6;
   $4_1 = Math_fround(Math_floor($11));
   block4 : {
    if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
     $2_1 = ~~$4_1;
     break block4;
    }
    $2_1 = -2147483648;
   }
   HEAP32[$1_1 >> 2] = $2_1 - 6;
   $8_1 = Math_fround(Math_ceil($8_1));
   block6 : {
    if (Math_fround(Math_abs($8_1)) < Math_fround(2147483648.0)) {
     $6_1 = ~~$8_1;
     break block6;
    }
    $6_1 = -2147483648;
   }
   $2_1 = ($6_1 - $2_1 | 0) + 12 | 0;
   HEAP32[$1_1 + 8 >> 2] = $2_1 << 1;
   $7_1 = Math_fround(Math_ceil($7_1));
   block8 : {
    if (Math_fround(Math_abs($7_1)) < Math_fround(2147483648.0)) {
     $6_1 = ~~$7_1;
     break block8;
    }
    $6_1 = -2147483648;
   }
   $0_1 = ($6_1 - $0_1 | 0) + 12 | 0;
   HEAP32[$1_1 + 12 >> 2] = $0_1 << 1;
   $6_1 = ($2_1 | 0) < 257 & ($0_1 | 0) < 257;
  }
  return $6_1 | 0;
 }
 
 function $8($0_1, $1_1, $2_1, $3_1, $4_1, $5_1) {
  $0_1 = $0_1 | 0;
  $1_1 = $1_1 | 0;
  $2_1 = $2_1 | 0;
  $3_1 = $3_1 | 0;
  $4_1 = $4_1 | 0;
  $5_1 = $5_1 | 0;
  var $6_1 = Math_fround(0), $7_1 = 0, $8_1 = Math_fround(0), $9_1 = 0, $10 = 0, $11 = Math_fround(0), $12 = 0, $13 = 0, $14 = Math_fround(0), $15 = 0, $16 = 0, $17 = 0, $18 = Math_fround(0), $19 = 0, $20 = 0, $21 = Math_fround(0), $22 = Math_fround(0), $23 = Math_fround(0), $24 = 0, $25 = Math_fround(0), $26 = 0, $27 = 0, $28 = 0, $29 = 0, $30 = 0, $31 = Math_fround(0), $32 = Math_fround(0), $33 = Math_fround(0), $34 = Math_fround(0), $35 = Math_fround(0), $36 = Math_fround(0), $37 = 0, $38 = Math_fround(0), $39 = Math_fround(0), $40 = Math_fround(0);
  $7_1 = global$0 - 816 | 0;
  global$0 = $7_1;
  block : {
   if ((512 - $2_1 | 512 - $1_1) >>> 0 > 511) {
    break block
   }
   if (!$7($3_1, $7_1 + 800 | 0)) {
    break block
   }
   $24 = $5_1;
   $16 = HEAP32[$7_1 + 808 >> 2];
   $17 = HEAP32[$7_1 + 812 >> 2];
   $5_1 = Math_imul($16, $17) << 2;
   if (($24 | 0) < ($5_1 | 0)) {
    break block
   }
   HEAP32[$7_1 + 796 >> 2] = $17;
   HEAP32[$7_1 + 792 >> 2] = $16;
   HEAP32[$7_1 + 788 >> 2] = $2_1;
   HEAP32[$7_1 + 784 >> 2] = $1_1;
   HEAP32[$7_1 + 780 >> 2] = $4_1;
   HEAP32[$7_1 + 776 >> 2] = $0_1;
   if (($5_1 | 0) > 0) {
    while (1) {
     HEAP8[$4_1 | 0] = 0;
     $4_1 = $4_1 + 1 | 0;
     $5_1 = $5_1 - 1 | 0;
     if ($5_1) {
      continue
     }
     break;
    }
   }
   $8_1 = HEAPF32[$3_1 + 120 >> 2];
   $31 = $8_1 < Math_fround(-2.0) ? Math_fround(-.6399999856948853) : Math_fround(($8_1 > Math_fround(2.0) ? Math_fround(2.0) : $8_1) * Math_fround(.3199999928474426));
   $32 = Math_fround($2_1 >>> 0);
   $33 = Math_fround($1_1 >>> 0);
   $34 = Math_fround(HEAP32[$7_1 + 804 >> 2]);
   $35 = Math_fround(HEAP32[$7_1 + 800 >> 2]);
   $16 = 0;
   $8_1 = HEAPF32[$3_1 + 124 >> 2];
   $36 = Math_fround(($8_1 < Math_fround(-1.0) ? Math_fround(-1.0) : $8_1 > Math_fround(1.0) ? Math_fround(1.0) : $8_1) * Math_fround(-.1899999976158142));
   $17 = 1;
   while (1) {
    $8_1 = Math_fround(Math_fround($13 >>> 0) / Math_fround(19.0));
    $8_1 = $8_1 > Math_fround(1.0) ? Math_fround(1.0) : $8_1;
    $25 = Math_fround($8_1 * Math_fround($8_1 * $8_1));
    $11 = Math_fround(Math_fround(1.0) - $8_1);
    $18 = Math_fround($11 * Math_fround($11 * $11));
    $6_1 = Math_fround($11 * Math_fround(3.0));
    $21 = Math_fround($8_1 * Math_fround($8_1 * $6_1));
    $14 = Math_fround($8_1 * Math_fround($11 * $6_1));
    $0_1 = $7_1 + 176 | 0;
    $37 = $0_1 + Math_imul($17 & 1, 300) | 0;
    $24 = Math_imul($16 & 1, 300) + $0_1 | 0;
    $4_1 = -24;
    $1_1 = ($13 | 0) != 20;
    while (1) {
     $2_1 = ($7_1 + $4_1 | 0) + 168 | 0;
     if ($1_1) {
      $0_1 = $3_1 + $4_1 | 0;
      $6_1 = Math_fround(Math_fround($25 * HEAPF32[$0_1 + 96 >> 2]) + Math_fround(Math_fround($21 * HEAPF32[$0_1 + 72 >> 2]) + Math_fround(Math_fround($18 * HEAPF32[$0_1 + 24 >> 2]) + Math_fround($14 * HEAPF32[$0_1 + 48 >> 2]))));
     } else {
      $6_1 = HEAPF32[($3_1 + $4_1 | 0) + 120 >> 2]
     }
     HEAPF32[$2_1 >> 2] = $6_1;
     $4_1 = $4_1 + 4 | 0;
     if ($4_1) {
      continue
     }
     break;
    };
    $6_1 = Math_fround(Math_fround($8_1 + Math_fround(-.3199999928474426)) / Math_fround(.3400000035762787));
    $6_1 = Math_fround(Math_fround(1.0) - Math_fround($6_1 * $6_1));
    $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
    $25 = Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)));
    $6_1 = HEAPF32[$7_1 + 152 >> 2];
    $18 = HEAPF32[$7_1 + 144 >> 2];
    $21 = Math_fround(Math_fround($6_1 - $18) * Math_fround(.5));
    $14 = Math_fround(Math_abs($21));
    $14 = Math_fround(Math_fround(Math_fround(2.5) / ($14 < Math_fround(6.0) ? Math_fround(6.0) : $14)) + Math_fround(1.0));
    $38 = Math_fround(-$14);
    $22 = HEAPF32[$7_1 + 156 >> 2];
    $23 = HEAPF32[$7_1 + 148 >> 2];
    $39 = Math_fround(Math_fround($22 - $23) * Math_fround(.5));
    $22 = Math_fround(Math_fround($23 + $22) * Math_fround(.5));
    $18 = Math_fround(Math_fround($18 + $6_1) * Math_fround(.5));
    $23 = Math_fround(Math_fround(Math_fround(Math_fround(HEAPF32[$7_1 + 164 >> 2] + Math_fround(132.0)) * $32) / Math_fround(156.0)) + Math_fround(-.5));
    $11 = Math_fround($11 * Math_fround($11 * Math_fround($8_1 * Math_fround($8_1 * Math_fround(16.0)))));
    $5_1 = 0;
    $1_1 = -1;
    $40 = HEAPF32[$7_1 + 160 >> 2];
    while (1) {
     block5 : {
      block4 : {
       $0_1 = $1_1;
       $1_1 = $0_1 + 1 | 0;
       if (($1_1 | 0) == 14) {
        break block4
       }
       if (!$1_1) {
        break block4
       }
       $8_1 = Math_fround($0_1 | 0);
       $6_1 = Math_fround(Math_fround(Math_fround($8_1 + $8_1) / Math_fround(12.0)) + Math_fround(-1.0));
       break block5;
      }
      $6_1 = $5_1 ? $14 : $38;
     }
     $0_1 = $5_1 + $24 | 0;
     HEAPF32[$0_1 + 12 >> 2] = $23;
     $8_1 = Math_fround(Math_fround(Math_fround($21 * $6_1) + $18) - $35);
     HEAPF32[$0_1 >> 2] = $8_1 + $8_1;
     $8_1 = $6_1 < Math_fround(-1.0) ? Math_fround(-1.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     $6_1 = Math_fround(Math_fround(Math_fround(Math_fround($39 * $6_1) + $22) + Math_fround($31 * Math_fround($11 * Math_fround(Math_fround(1.0) - Math_fround($8_1 * $8_1))))) - $34);
     HEAPF32[$0_1 + 4 >> 2] = $6_1 + $6_1;
     $26 = $0_1 + 8 | 0;
     $6_1 = Math_fround($40 * $8_1);
     HEAPF32[$26 >> 2] = Math_fround(Math_fround(($6_1 < Math_fround(-71.9000015258789) ? Math_fround(.09999847412109375) : Math_fround(($6_1 > Math_fround(71.9000015258789) ? Math_fround(71.9000015258789) : $6_1) + Math_fround(72.0))) * $33) / Math_fround(144.0)) + Math_fround(-.5);
     $29 = $0_1 + 16 | 0;
     $6_1 = Math_fround(Math_fround($36 + $8_1) / Math_fround(1.1200000047683716));
     $6_1 = Math_fround(Math_fround(1.0) - Math_fround($6_1 * $6_1));
     $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > Math_fround(1.0) ? Math_fround(1.0) : $6_1;
     HEAPF32[$29 >> 2] = Math_fround(Math_fround($25 * Math_fround(Math_fround($6_1 * $6_1) * Math_fround(Math_fround(3.0) - Math_fround($6_1 + $6_1)))) * Math_fround(-.15000000596046448)) + Math_fround(Math_fround(Math_fround(Math_fround($8_1 * Math_fround($8_1 * Math_fround(-.125))) * $8_1) * $8_1) + Math_fround(1.0));
     block6 : {
      if (!$13) {
       break block6
      }
      if (!$5_1) {
       break block6
      }
      $15 = $7_1 + 120 | 0;
      $2_1 = $5_1 + $37 | 0;
      $4_1 = $2_1 - 20 | 0;
      HEAP32[$15 + 16 >> 2] = HEAP32[$4_1 + 16 >> 2];
      $12 = $4_1 + 8 | 0;
      $10 = HEAP32[$12 + 4 >> 2];
      $9_1 = $15 + 8 | 0;
      HEAP32[$9_1 >> 2] = HEAP32[$12 >> 2];
      HEAP32[$9_1 + 4 >> 2] = $10;
      $9_1 = HEAP32[$4_1 + 4 >> 2];
      HEAP32[$7_1 + 120 >> 2] = HEAP32[$4_1 >> 2];
      HEAP32[$7_1 + 124 >> 2] = $9_1;
      $9_1 = $2_1 + 8 | 0;
      $12 = HEAP32[$9_1 + 4 >> 2];
      $27 = $7_1 + 96 | 0;
      $4_1 = $27 + 8 | 0;
      HEAP32[$4_1 >> 2] = HEAP32[$9_1 >> 2];
      HEAP32[$4_1 + 4 >> 2] = $12;
      $10 = $2_1 + 16 | 0;
      HEAP32[$27 + 16 >> 2] = HEAP32[$10 >> 2];
      $4_1 = HEAP32[$2_1 + 4 >> 2];
      HEAP32[$7_1 + 96 >> 2] = HEAP32[$2_1 >> 2];
      HEAP32[$7_1 + 100 >> 2] = $4_1;
      $4_1 = $0_1 - 20 | 0;
      $12 = $4_1 + 8 | 0;
      $19 = HEAP32[$12 + 4 >> 2];
      $28 = $7_1 + 72 | 0;
      $20 = $28 + 8 | 0;
      HEAP32[$20 >> 2] = HEAP32[$12 >> 2];
      HEAP32[$20 + 4 >> 2] = $19;
      $20 = $4_1 + 16 | 0;
      HEAP32[$28 + 16 >> 2] = HEAP32[$20 >> 2];
      $19 = HEAP32[$4_1 + 4 >> 2];
      HEAP32[$7_1 + 72 >> 2] = HEAP32[$4_1 >> 2];
      HEAP32[$7_1 + 76 >> 2] = $19;
      $30 = $7_1 + 776 | 0;
      $9($30, $15, $27, $28);
      $15 = $7_1 + 48 | 0;
      HEAP32[$15 + 16 >> 2] = HEAP32[$10 >> 2];
      $19 = HEAP32[$9_1 + 4 >> 2];
      $10 = $15 + 8 | 0;
      HEAP32[$10 >> 2] = HEAP32[$9_1 >> 2];
      HEAP32[$10 + 4 >> 2] = $19;
      $9_1 = HEAP32[$2_1 + 4 >> 2];
      HEAP32[$7_1 + 48 >> 2] = HEAP32[$2_1 >> 2];
      HEAP32[$7_1 + 52 >> 2] = $9_1;
      $9_1 = HEAP32[$26 + 4 >> 2];
      $10 = $7_1 + 24 | 0;
      $2_1 = $10 + 8 | 0;
      HEAP32[$2_1 >> 2] = HEAP32[$26 >> 2];
      HEAP32[$2_1 + 4 >> 2] = $9_1;
      HEAP32[$10 + 16 >> 2] = HEAP32[$29 >> 2];
      $2_1 = HEAP32[$0_1 + 4 >> 2];
      HEAP32[$7_1 + 24 >> 2] = HEAP32[$0_1 >> 2];
      HEAP32[$7_1 + 28 >> 2] = $2_1;
      $2_1 = HEAP32[$12 + 4 >> 2];
      $0_1 = $7_1 + 8 | 0;
      HEAP32[$0_1 >> 2] = HEAP32[$12 >> 2];
      HEAP32[$0_1 + 4 >> 2] = $2_1;
      HEAP32[$7_1 + 16 >> 2] = HEAP32[$20 >> 2];
      $0_1 = HEAP32[$4_1 + 4 >> 2];
      HEAP32[$7_1 >> 2] = HEAP32[$4_1 >> 2];
      HEAP32[$7_1 + 4 >> 2] = $0_1;
      $9($30, $15, $10, $7_1);
     }
     $5_1 = $5_1 + 20 | 0;
     if (($5_1 | 0) != 300) {
      continue
     }
     break;
    };
    $17 = $17 + 1 | 0;
    $16 = $16 + 1 | 0;
    $13 = $13 + 1 | 0;
    if (($13 | 0) != 21) {
     continue
    }
    break;
   };
   $13 = 1;
  }
  global$0 = $7_1 + 816 | 0;
  return $13 | 0;
 }
 
 function $9($0_1, $1_1, $2_1, $3_1) {
  var $4_1 = Math_fround(0), $5_1 = Math_fround(0), $6_1 = Math_fround(0), $7_1 = Math_fround(0), $8_1 = Math_fround(0), $9_1 = Math_fround(0), $10 = 0, $11 = Math_fround(0), $12 = Math_fround(0), $13 = Math_fround(0), $14 = 0, $15 = Math_fround(0), $16 = 0, $17 = 0, $18 = 0, $19 = 0, $20 = 0, $21 = 0, $22 = 0, $23 = Math_fround(0), $24 = Math_fround(0), $25 = Math_fround(0), $26 = Math_fround(0), $27 = Math_fround(0), $28 = Math_fround(0), $29 = Math_fround(0), $30 = Math_fround(0), $31 = Math_fround(0), $32 = Math_fround(0), $33 = Math_fround(0), $34 = Math_fround(0), $35 = Math_fround(0), $36 = Math_fround(0), $37 = 0;
  block : {
   $5_1 = HEAPF32[$2_1 >> 2];
   $12 = HEAPF32[$1_1 >> 2];
   $24 = Math_fround($5_1 - $12);
   $4_1 = HEAPF32[$3_1 + 4 >> 2];
   $13 = HEAPF32[$1_1 + 4 >> 2];
   $25 = Math_fround($4_1 - $13);
   $9_1 = HEAPF32[$2_1 + 4 >> 2];
   $26 = Math_fround($9_1 - $13);
   $11 = HEAPF32[$3_1 >> 2];
   $15 = Math_fround($11 - $12);
   $8_1 = Math_fround(Math_fround($24 * $25) - Math_fround($26 * $15));
   if (Math_fround(Math_abs($8_1)) < Math_fround(9.999999747378752e-05)) {
    break block
   }
   $16 = HEAP32[$0_1 + 20 >> 2];
   $7_1 = Math_fround($16 - 1 | 0);
   $6_1 = $4_1 < $9_1 ? $9_1 : $4_1;
   $6_1 = $6_1 < $13 ? $13 : $6_1;
   $6_1 = $6_1 < Math_fround(0.0) ? Math_fround(0.0) : $6_1 > $7_1 ? $7_1 : $6_1;
   block2 : {
    if (Math_fround(Math_abs($6_1)) < Math_fround(2147483648.0)) {
     $22 = ~~$6_1;
     break block2;
    }
    $22 = -2147483648;
   }
   $6_1 = Math_fround($16 | 0);
   $4_1 = $4_1 > $9_1 ? $9_1 : $4_1;
   $4_1 = $4_1 > $13 ? $13 : $4_1;
   $4_1 = $4_1 < Math_fround(0.0) ? Math_fround(0.0) : $4_1 > $6_1 ? $6_1 : $4_1;
   block4 : {
    if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
     $14 = ~~$4_1;
     break block4;
    }
    $14 = -2147483648;
   }
   $10 = ($22 | 0) < ($14 | 0);
   $17 = HEAP32[$0_1 + 16 >> 2];
   $9_1 = Math_fround($17 | 0);
   $4_1 = $5_1 < $11 ? $5_1 : $11;
   $4_1 = $4_1 > $12 ? $12 : $4_1;
   $4_1 = $4_1 < Math_fround(0.0) ? Math_fround(0.0) : $4_1 > $9_1 ? $9_1 : $4_1;
   block6 : {
    if (Math_fround(Math_abs($4_1)) < Math_fround(2147483648.0)) {
     $16 = ~~$4_1;
     break block6;
    }
    $16 = -2147483648;
   }
   if ($10) {
    break block
   }
   $4_1 = Math_fround($17 - 1 | 0);
   $5_1 = $5_1 > $11 ? $5_1 : $11;
   $5_1 = $5_1 < $12 ? $12 : $5_1;
   $5_1 = $5_1 < Math_fround(0.0) ? Math_fround(0.0) : $4_1 < $5_1 ? $4_1 : $5_1;
   block8 : {
    if (Math_fround(Math_abs($5_1)) < Math_fround(2147483648.0)) {
     $17 = ~~$5_1;
     break block8;
    }
    $17 = -2147483648;
   }
   $29 = Math_fround(-$15);
   $9_1 = Math_fround(Math_fround(1.0) / $8_1);
   $11 = HEAPF32[$1_1 + 16 >> 2];
   $30 = Math_fround(HEAPF32[$3_1 + 16 >> 2] - $11);
   $31 = Math_fround(HEAPF32[$2_1 + 16 >> 2] - $11);
   $6_1 = HEAPF32[$1_1 + 12 >> 2];
   $32 = Math_fround(HEAPF32[$3_1 + 12 >> 2] - $6_1);
   $33 = Math_fround(HEAPF32[$2_1 + 12 >> 2] - $6_1);
   $15 = HEAPF32[$1_1 + 8 >> 2];
   $34 = Math_fround(HEAPF32[$3_1 + 8 >> 2] - $15);
   $35 = Math_fround(HEAPF32[$2_1 + 8 >> 2] - $15);
   while (1) {
    if (($16 | 0) <= ($17 | 0)) {
     $27 = Math_fround(Math_fround(Math_fround($14 | 0) + Math_fround(.5)) - $13);
     $36 = Math_fround($27 * $29);
     $1_1 = $16;
     while (1) {
      $2_1 = $1_1;
      $4_1 = Math_fround(Math_fround(Math_fround($1_1 | 0) + Math_fround(.5)) - $12);
      $5_1 = Math_fround($9_1 * Math_fround(Math_fround($4_1 * $25) + $36));
      block10 : {
       if ($5_1 < Math_fround(-9.999999747378752e-05)) {
        break block10
       }
       $4_1 = Math_fround($9_1 * Math_fround(Math_fround($24 * $27) - Math_fround($26 * $4_1)));
       if ($4_1 < Math_fround(-9.999999747378752e-05)) {
        break block10
       }
       if (Math_fround($5_1 + $4_1) > Math_fround(1.000100016593933)) {
        break block10
       }
       $21 = HEAP32[$0_1 + 12 >> 2];
       $7_1 = Math_fround($21 - 1 | 0);
       $8_1 = Math_fround(Math_fround($4_1 * $32) + Math_fround(Math_fround($5_1 * $33) + $6_1));
       $8_1 = $8_1 < Math_fround(0.0) ? Math_fround(0.0) : $8_1 > $7_1 ? $7_1 : $8_1;
       block12 : {
        if (Math_fround(Math_abs($8_1)) < Math_fround(2147483648.0)) {
         $3_1 = ~~$8_1;
         break block12;
        }
        $3_1 = -2147483648;
       }
       $23 = Math_fround($3_1 | 0);
       $18 = HEAP32[$0_1 + 8 >> 2];
       $28 = Math_fround($18 - 1 | 0);
       $7_1 = Math_fround(Math_fround($4_1 * $34) + Math_fround(Math_fround($5_1 * $35) + $15));
       $7_1 = $7_1 < Math_fround(0.0) ? Math_fround(0.0) : $7_1 > $28 ? $28 : $7_1;
       block14 : {
        if (Math_fround(Math_abs($7_1)) < Math_fround(2147483648.0)) {
         $10 = ~~$7_1;
         break block14;
        }
        $10 = -2147483648;
       }
       $23 = Math_fround($8_1 - $23);
       $8_1 = Math_fround($7_1 - Math_fround($10 | 0));
       $20 = Math_imul($3_1, $18) + $10 << 2;
       $19 = HEAP32[$0_1 >> 2];
       $37 = $20 + $19 | 0;
       $1_1 = 0;
       $3_1 = (($21 | 0) > ($3_1 + 1 | 0) ? $18 << 2 : 0) + $20 | 0;
       $21 = $3_1 + $19 | 0;
       $10 = (($18 | 0) > ($10 + 1 | 0)) << 2;
       $18 = $19 + ($10 + $20 | 0) | 0;
       $10 = $19 + ($3_1 + $10 | 0) | 0;
       $4_1 = Math_fround(Math_fround($4_1 * $30) + Math_fround(Math_fround($5_1 * $31) + $11));
       $19 = HEAP32[$0_1 + 4 >> 2] + (Math_imul(HEAP32[$0_1 + 16 >> 2], $14) + $2_1 << 2) | 0;
       while (1) {
        $20 = $1_1 + $19 | 0;
        $3_1 = HEAPU8[$1_1 + $21 | 0];
        $7_1 = Math_fround(Math_fround($8_1 * Math_fround(HEAPU8[$1_1 + $10 | 0] - $3_1 | 0)) + Math_fround($3_1 >>> 0));
        $3_1 = HEAPU8[$1_1 + $37 | 0];
        $5_1 = Math_fround(Math_fround($8_1 * Math_fround(HEAPU8[$1_1 + $18 | 0] - $3_1 | 0)) + Math_fround($3_1 >>> 0));
        $5_1 = Math_fround(Math_fround(Math_fround(Math_fround($23 * Math_fround($7_1 - $5_1)) + $5_1) * (($1_1 | 0) == 3 ? Math_fround(1.0) : $4_1)) + Math_fround(.5));
        block16 : {
         if ($5_1 < Math_fround(4294967296.0) & $5_1 >= Math_fround(0.0)) {
          $3_1 = ~~$5_1 >>> 0;
          break block16;
         }
         $3_1 = 0;
        }
        HEAP8[$20 | 0] = $3_1;
        $1_1 = $1_1 + 1 | 0;
        if (($1_1 | 0) != 4) {
         continue
        }
        break;
       };
      }
      $1_1 = $2_1 + 1 | 0;
      if (($2_1 | 0) != ($17 | 0)) {
       continue
      }
      break;
     };
    }
    $1_1 = ($14 | 0) == ($22 | 0);
    $14 = $14 + 1 | 0;
    if (!$1_1) {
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
  "cat_photo_depth_fit": $0, 
  "cat_photo_relief": $1, 
  "cat_photo_yaw_fit": $2, 
  "cat_photo_depth": $5, 
  "cat_photo_yaw": $6, 
  "cat_coat_bounds": $7, 
  "cat_photo_coat": $8, 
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
