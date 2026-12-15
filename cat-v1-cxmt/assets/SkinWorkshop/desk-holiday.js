// 2025 https://www.forestry.gov.cn/c/www/szxx/594663.jhtml
// 2026 https://www.gov.cn/zhengce/zhengceku/202511/content_7047091.htm
// 2027 https://www.gov.cn/zhengce/content/202611/content_7085101.htm
// Statutory days https://app.www.gov.cn/govdata/gov/202411/12/521605/article.html
// Calendar https://www.hko.gov.hk/en/gts/time/conversion1_text.htm
// Companion of DeskHoliday.swift. All dates use Beijing civil days, even in
// browsers running outside China. No fetch or platform holiday API.
(function (global) {
  'use strict';
  const DAY = 86400000;
  const day = (y, md) => Date.UTC(y, Math.floor(md / 100) - 1, md % 100) / DAY;
  const weekend = n => [0, 6].includes(((n + 4) % 7 + 7) % 7);

  // 国办发明电〔2024〕12号、〔2025〕7号、〔2026〕10号. Inclusive intervals already
  // account for adjoining weekends and replacement working days.
  const published = {
    2025: [['元旦',101,101], ['春节',128,204], ['清明',404,406], ['五一',501,505],
           ['端午',531,602], ['双节',1001,1008]],
    2026: [['元旦',101,103], ['春节',215,223], ['清明',404,406], ['五一',501,505],
           ['端午',619,621], ['中秋',925,927], ['国庆',1001,1007]],
    2027: [['元旦',101,103], ['春节',205,213], ['清明',403,405], ['五一',501,505],
           ['端午',609,609], ['中秋',915,915], ['国庆',1001,1007]]
  };

  // Gregorian MMDD of lunar 1/1, Qingming, lunar 5/5 and lunar 8/15.
  const anchors = [
    [126,404,528,1003], [213,404,616,922], [203,405,605,912], [123,405,624,1001], // 2028
    [211,404,612,919], [131,404,601,908], [219,405,620,927], [208,405,610,916], // 2032
    [128,404,530,1004], [215,404,618,924], [204,405,607,913], [124,405,527,1002], // 2036
    [212,404,614,920], [201,404,603,910], [122,404,622,928], [210,405,611,917], // 2040
    [130,404,531,1005], [217,404,619,925], [206,404,608,915], [126,405,529,1004], // 2044
    [214,404,615,922], [202,404,604,911], [123,404,623,930], [211,405,613,919], // 2048
    [201,404,601,907], [219,404,620,926], [208,404,610,916], [128,405,530,1005], // 2052
    [215,404,617,924], [204,404,606,913], [124,404,625,1002], [212,405,614,921], // 2056
    [202,404,603,909], [121,404,622,928], [209,404,611,917], [129,405,601,1006], // 2060
    [217,404,619,925], [205,404,608,915], [126,404,528,1003], [214,405,616,923], // 2064
    [203,404,604,911], [123,404,623,929], [211,404,613,919], [131,405,602,908], // 2068
    [219,404,620,926], [207,404,610,916], [127,404,530,1005], [215,404,617,924], // 2072
    [205,404,606,912], [124,404,624,1001], [212,404,614,920], [202,404,604,910], // 2076
    [122,404,622,928], [209,404,611,917], [129,404,601,1006], [217,404,619,926], // 2080
    [206,404,607,914], [126,404,527,1003], [214,404,615,922], [203,404,605,911], // 2084
    [124,404,623,929], [210,404,613,918], [130,404,602,908], [218,404,621,927], // 2088
    [207,404,609,916], [127,404,529,1005], [215,404,617,924], [205,404,606,913], // 2092
    [125,404,624,930], [212,404,614,920], [201,404,604,909], [121,404,623,929], // 2096
    [209,405,612,918], // 2100
  ];

  function festivalDays(year) {
    const dates = anchors[year - 2028];
    if (dates) return dates.map(md => day(year, md));
    // Approximation outside the tables only.
    const lunar = new Intl.DateTimeFormat('en-u-ca-chinese', {
      timeZone: 'UTC', month: 'numeric', day: 'numeric'
    });
    function find(start, month, target) {
      const first = day(year, start);
      for (let n = first; n < first + 50; n++) {
        const parts = lunar.formatToParts(n * DAY);
        if (+parts.find(p => p.type === 'month').value === month &&
            +parts.find(p => p.type === 'day').value === target) return n;
      }
      return first + 20;
    }
    const q = day(2100, 405) + Math.round((year - 2100) * 365.2422);
    return [find(115,1,1), q, find(520,5,5), find(901,8,15)];
  }

  // 国务院令第795号. Estimate only the statutory days, neighbouring weekends
  // and weekday compensation. Do not guess days swapped by future notices.
  function estimate(year) {
    function interval(name, first, count) {
      let last = first - 1;
      while (weekend(first - 1)) first--;
      while (count) {
        last++;
        if (!weekend(last)) count--;
      }
      while (weekend(last + 1)) last++;
      return [name, first, last];
    }
    const [spring, qingming, dragon, autumn] = festivalDays(year);
    const breaks = [interval('元旦',day(year,101),1), interval('春节',spring-1,4),
      interval('清明',qingming,1), interval('五一',day(year,501),2), interval('端午',dragon,1)];
    const mid = interval('中秋',autumn,1), national = interval('国庆',day(year,1001),3);
    if (mid[1] <= national[2] + 1 && national[1] <= mid[2] + 1) {
      breaks.push(interval('双节',Math.min(autumn,day(year,1001)),4));
    } else {
      breaks.push(...(mid[1] < national[1] ? [mid, national] : [national, mid]));
    }
    return breaks;
  }

  function next(date = new Date()) {
    const today = Math.floor((+date + 28800000) / DAY);
    const year = new Date(today * DAY).getUTCFullYear();
    const iso = n => new Date(n * DAY).toISOString().slice(0, 10);
    function yearBreaks(y) {
      const fixed = published[y];
      return fixed ? fixed.map(([name,a,b]) => [name,day(y,a),day(y,b)]) : estimate(y);
    }
    // A January break can start during the preceding December.
    const item = yearBreaks(year).find(row => row[2] >= today);
    const [name, first, last] = item || yearBreaks(year + 1)[0];
    return {
      name, days: Math.max(0, first - today), estimated: !published[item ? year : year + 1],
      start: iso(first), end: iso(last)
    };
  }

  global.DeskHoliday = Object.freeze({ next });
})(window);
