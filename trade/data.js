// ============================================================
// 丝绸之路贸易网络 数据模型
// ============================================================

const CITIES = [
  { id: "changan",   name: "长安",       en: "Chang'an",     x: 1230, y: 420, flag: "🇨🇳", region: "东亚",
    era: "汉唐",       population: "百万级",
    desc: "汉唐帝国的心脏，丝绸之路东方起点。万国来朝，胡商云集，西市与东市是当时世界最繁忙的商品集散地。",
    keyGoods: ["丝绸", "瓷器", "茶叶", "铁器"],
    culture: ["儒家", "佛教", "遣唐使"],
    notable: ["张骞出使西域始发地", "玄奘西行出发点", "盛唐胡旋舞之都"]
  },
  { id: "luoyang",   name: "洛阳",       en: "Luoyang",      x: 1260, y: 460, flag: "🇨🇳", region: "中原",
    era: "东汉至唐",   population: "数十万",
    desc: "东汉首都，班超经略西域的后方基地。白马寺的建立使这里成为佛教入华的第一站。",
    keyGoods: ["丝绸", "铜镜", "漆器"],
    culture: ["佛教入华", "汉赋"],
    notable: ["班超经营西域", "白马寺"]
  },
  { id: "dunhuang",  name: "敦煌",       en: "Dunhuang",     x: 1080, y: 400, flag: "🇨🇳", region: "河西走廊",
    era: "汉唐",       population: "数万",
    desc: "河西走廊西端咽喉，出玉门关前最后一座绿洲城市。莫高窟壁画记录了千年来商旅往来的故事。",
    keyGoods: ["丝绸", "纸张", "经卷"],
    culture: ["佛教艺术", "粟特商团"],
    notable: ["莫高窟", "玉门关", "阳关"]
  },
  { id: "kashgar",   name: "喀什",       en: "Kashgar",      x: 930, y: 380, flag: "🇨🇳", region: "西域",
    era: "汉唐至今",   population: "数万",
    desc: "西域十字路口，南北两道汇合之处。艾提尕尔清真寺与巴扎见证了多民族、多宗教的交融。",
    keyGoods: ["玉石", "香料", "地毯"],
    culture: ["伊斯兰教", "突厥语"],
    notable: ["葱岭古道起点", "千年巴扎"]
  },
  { id: "samarkand", name: "撒马尔罕",   en: "Samarkand",    x: 820, y: 350, flag: "🇺🇿", region: "中亚",
    era: "阿契美尼德—帖木儿", population: "十万级",
    desc: "中亚珍珠，粟特文明中心。亚历山大大帝曾惊叹：此城比想象更美。纸的秘密在此泄露给阿拉伯世界。",
    keyGoods: ["纸张", "青金石", "丝绸", "葡萄酒"],
    culture: ["粟特文化", "造纸术西传"],
    notable: ["雷吉斯坦广场", "帖木儿帝国首都", "怛罗斯之战"]
  },
  { id: "bukhara",   name: "布哈拉",     en: "Bukhara",      x: 780, y: 360, flag: "🇺🇿", region: "中亚",
    era: "萨曼王朝",   population: "数十万",
    desc: "伊斯兰学术中心，伊玛目布哈里的故乡。经学院遍布城中，是丝绸之路的知识之都。",
    keyGoods: ["地毯", "香料", "马匹"],
    culture: ["伊斯兰法学", "苏菲派"],
    notable: ["波伊·卡扬经学院"]
  },
  { id: "baghdad",   name: "巴格达",     en: "Baghdad",      x: 580, y: 430, flag: "🇮🇶", region: "两河流域",
    era: "阿拔斯王朝", population: "百万级",
    desc: "阿拔斯王朝的\"和平之城\"，智慧之家将希腊、波斯、印度典籍译为阿拉伯语，再回流欧洲。",
    keyGoods: ["玻璃", "纸", "香料", "黄金"],
    culture: ["百年翻译运动", "伊斯兰黄金时代"],
    notable: ["智慧之家", "哈里发哈伦·拉希德"]
  },
  { id: "damascus",  name: "大马士革",   en: "Damascus",     x: 520, y: 420, flag: "🇸🇾", region: "黎凡特",
    era: "倭马亚王朝", population: "数十万",
    desc: "世界最古老的持续居住城市之一。倭马亚大清真寺是伊斯兰建筑的典范。",
    keyGoods: ["大马士革钢", "玻璃", "纺织品"],
    culture: ["倭马亚王朝", "伊斯兰艺术"],
    notable: ["倭马亚大清真寺"]
  },
  { id: "constanti", name: "君士坦丁堡", en: "Constantinople", x: 280, y: 330, flag: "🇹🇷", region: "巴尔干",
    era: "拜占庭—奥斯曼", population: "数十万",
    desc: "欧亚桥梁。圣索菲亚大教堂横跨基督教与伊斯兰两大时代。威尼斯商人和热那亚商团在此集散东方货物。",
    keyGoods: ["丝绸", "香料", "玻璃", "葡萄酒"],
    culture: ["拜占庭艺术", "东正教"],
    notable: ["圣索菲亚大教堂", "君士坦丁堡陷落 1453"]
  },
  { id: "rome",      name: "罗马",       en: "Rome",         x: 150, y: 400, flag: "🇮🇹", region: "南欧",
    era: "罗马帝国",   population: "百万级",
    desc: "丝绸之路西方终点。罗马贵族对丝绸的狂热使帝国黄金大量外流，以至于元老院多次下令禁穿丝绸。",
    keyGoods: ["玻璃", "葡萄酒", "黄金"],
    culture: ["古罗马", "基督教"],
    notable: ["提比略禁丝令", "丝绸黄金之争"]
  },
  { id: "venice",    name: "威尼斯",     en: "Venice",       x: 210, y: 360, flag: "🇮🇹", region: "亚得里亚海",
    era: "中世纪",     population: "数十万",
    desc: "海上丝绸之路的西方枢纽。马可·波罗从这里出发，也在这里口述东方见闻。",
    keyGoods: ["香料", "丝绸", "玻璃"],
    culture: ["威尼斯商帮", "马可·波罗"],
    notable: ["马可·波罗游记"]
  },
  { id: "alexandria",name: "亚历山大港", en: "Alexandria",   x: 340, y: 490, flag: "🇪🇬", region: "北非",
    era: "托勒密—阿拉伯", population: "数十万",
    desc: "地中海与红海之间的转口港。古代图书馆曾收藏人类半数的智慧。",
    keyGoods: ["纸草", "香料", "谷物"],
    culture: ["希腊化文明", "古代图书馆"],
    notable: ["亚历山大灯塔", "图书馆"]
  },
  { id: "cairo",     name: "开罗",       en: "Cairo",        x: 360, y: 470, flag: "🇪🇬", region: "北非",
    era: "法蒂玛—马穆鲁克", population: "数十万",
    desc: "法蒂玛王朝首都，连接红海与地中海的商业枢纽。艾资哈尔大学是伊斯兰世界最古老的学府。",
    keyGoods: ["香料", "糖", "纸张"],
    culture: ["伊斯兰学术"],
    notable: ["艾资哈尔大学", "汗哈利利市场"]
  },
  { id: "guanzhou",  name: "广州",       en: "Guangzhou",    x: 1300, y: 590, flag: "🇨🇳", region: "华南",
    era: "唐宋",       population: "数十万",
    desc: "海上丝绸之路东方第一大港。蕃坊中阿拉伯、波斯商人聚居，怀圣寺是中国最古老的清真寺。",
    keyGoods: ["瓷器", "茶叶", "丝绸"],
    culture: ["蕃坊文化", "伊斯兰教"],
    notable: ["怀圣寺", "市舶司"]
  },
  { id: "quangzhou", name: "泉州",       en: "Quanzhou",     x: 1310, y: 560, flag: "🇨🇳", region: "东南沿海",
    era: "宋元",       population: "数十万",
    desc: "宋元东方第一大港，被誉为\"刺桐港\"。清净寺、开元寺、天后宫并列，见证世界宗教博物馆。",
    keyGoods: ["瓷器", "丝绸", "香料"],
    culture: ["世界宗教博物馆"],
    notable: ["清净寺", "九日山祈风石刻"]
  },
  { id: "malacca",   name: "满剌加",     en: "Malacca",      x: 1120, y: 640, flag: "🇲🇾", region: "东南亚",
    era: "15—16世纪",  population: "数万",
    desc: "马六甲海峡咽喉，郑和船队的重要补给港。葡萄牙人到来后成为东西贸易争夺焦点。",
    keyGoods: ["香料", "锡", "瓷器"],
    culture: ["郑和下西洋"],
    notable: ["三宝山", "葡萄牙占领"]
  },
  { id: "calicut",   name: "古里",       en: "Calicut",      x: 900, y: 650, flag: "🇮🇳", region: "南印度",
    era: "中世纪",     population: "数万",
    desc: "胡椒之都，郑和与达·伽马都曾到访。中西海上贸易在此交汇。",
    keyGoods: ["胡椒", "香料", "宝石"],
    culture: ["印度教", "伊斯兰教"],
    notable: ["郑和碑", "达·伽马登陆"]
  }
];

const ROUTES = [
  {
    id: "r_changan_dunhuang", name: "河西走廊",
    from: "changan", to: "dunhuang", via: ["luoyang"],
    color: "#f6c453", type: "silk",
    goods: ["丝绸", "瓷器", "铁器"],
    text: "河西走廊：\"张国臂掖，以通西域\"。商旅从长安出发，经凉州、甘州、肃州，越祁连山北麓，直抵敦煌。"
  },
  {
    id: "r_dunhuang_samarkand", name: "西域南道",
    from: "dunhuang", to: "samarkand", via: ["kashgar"],
    color: "#c8485b", type: "spice",
    goods: ["玉石", "香料", "青金石"],
    text: "西域南道：出阳关沿塔克拉玛干南缘，经和田、莎车，越葱岭抵河中。\"春风不度玉门关\"，商队须自备水与勇气。"
  },
  {
    id: "r_samarkand_baghdad", name: "呼罗珊大道",
    from: "samarkand", to: "baghdad", via: ["bukhara"],
    color: "#3fb37f", type: "jade",
    goods: ["纸张", "香料", "马匹"],
    text: "呼罗珊大道：从河中地区穿越伊朗高原，抵达阿拔斯首都。造纸术沿着这条路从撒马尔罕传向整个伊斯兰世界。"
  },
  {
    id: "r_baghdad_damascus", name: "新月沃地",
    from: "baghdad", to: "damascus", via: [],
    color: "#b583ff", type: "paper",
    goods: ["玻璃", "香料", "纺织品"],
    text: "新月沃地：两河与黎凡特之间的走廊。智慧之家的译稿、大马士革的钢刀、都沿着这条路流转。"
  },
  {
    id: "r_damascus_constanti", name: "安纳托利亚商路",
    from: "damascus", to: "constanti", via: [],
    color: "#f2b5c2", type: "silk",
    goods: ["丝绸", "玻璃", "葡萄酒"],
    text: "安纳托利亚商路：翻越托罗斯山脉，直抵拜占庭首都。威尼斯与热那亚商人在此等候东方货物。"
  },
  {
    id: "r_constanti_rome", name: "地中海航线",
    from: "constanti", to: "rome", via: ["venice"],
    color: "#3fa8e5", type: "paper",
    goods: ["丝绸", "香料", "玻璃"],
    text: "地中海航线：从君士坦丁堡经爱琴海、亚得里亚海到达意大利。威尼斯商团垄断了丝绸进入欧洲的定价权。"
  },
  {
    id: "r_baghdad_cairo", name: "红海转口",
    from: "baghdad", to: "cairo", via: ["alexandria"],
    color: "#e6a23c", type: "spice",
    goods: ["香料", "糖", "纸张"],
    text: "红海转口：波斯湾或红海—尼罗河联运，使香料绕过君士坦丁堡直达马穆鲁克埃及，再转往欧洲。"
  },
  {
    id: "r_changan_guanzhou", name: "南北运河",
    from: "changan", to: "guanzhou", via: [],
    color: "#f6c453", type: "silk",
    goods: ["丝绸", "瓷器", "茶叶"],
    text: "南北运河：大运河与沿海航线把江南丝绸与瓷器运往广州，再出海。"
  },
  {
    id: "r_guanzhou_calicut", name: "南洋航线",
    from: "guanzhou", to: "calicut", via: ["quangzhou", "malacca"],
    color: "#3fa8e5", type: "paper",
    goods: ["瓷器", "丝绸", "香料"],
    text: "南洋航线：中国帆船经南海、马六甲海峡，横渡印度洋抵达古里。郑和宝船曾航行此线七次。"
  },
  {
    id: "r_calicut_cairo", name: "印度洋—红海",
    from: "calicut", to: "cairo", via: [],
    color: "#c8485b", type: "spice",
    goods: ["胡椒", "香料", "宝石"],
    text: "印度洋—红海航线：阿拉伯单桅船乘季风北渡，经亚丁湾入红海，在埃及卸货转往欧洲。"
  }
];

const GOODS = [
  // 丝绸
  { id: "silk",       cat: "textile", icon: "🧣", name: "丝绸", en: "Silk",
    origin: "中国", tags: ["奢侈品", "东方象征"],
    desc: "中国古代最高机密，曾与黄金等价。罗马帝国为购买丝绸导致黄金大量外流，元老院数度禁丝未果。",
    flow: ["长安 → 敦煌 → 撒马尔罕 → 巴格达 → 君士坦丁堡 → 罗马"],
    culture: "丝的秘密在公元6世纪被查士丁尼大帝派出的修士用竹杖偷运蚕种至拜占庭，此后丝绸在欧洲自产。"
  },
  { id: "brocade",    cat: "textile", icon: "🎎", name: "织锦", en: "Brocade",
    origin: "中国/波斯", tags: ["提花", "皇家贡品"],
    desc: "以金线、银线交织的提花织物。波斯萨珊织锦反向影响唐代纹样，联珠纹即其一。",
    flow: ["波斯 ↔ 长安 ↔ 君士坦丁堡"],
    culture: "联珠对鸟纹、对马纹等图案随丝路东西传播。"
  },
  // 香料
  { id: "pepper",     cat: "spice", icon: "🌶️", name: "胡椒", en: "Pepper",
    origin: "印度马拉巴尔", tags: ["黑金", "货币等价物"],
    desc: "中世纪欧洲香料之王。胡椒曾被当作货币使用，一磅胡椒值一头羊。达·伽马远航即为寻找胡椒。",
    flow: ["古里 → 亚丁 → 开罗 → 威尼斯 → 欧洲"],
    culture: "胡椒贸易的暴利催生了地理大发现。"
  },
  { id: "cinnamon",   cat: "spice", icon: "🪵", name: "肉桂", en: "Cinnamon",
    origin: "锡兰/中国南方", tags: ["香料", "药材"],
    desc: "古埃及已用于木乃伊制作。阿拉伯商人编造神鸟凤凰的故事以垄断来源。",
    flow: ["锡兰 → 亚丁 → 亚历山大 → 罗马"],
    culture: "希罗多德记载了关于肉桂的神秘传说。"
  },
  { id: "clove",      cat: "spice", icon: "🌰", name: "丁香", en: "Clove",
    origin: "摩鹿加群岛", tags: ["稀缺", "香料群岛"],
    desc: "仅产于香料群岛几座小岛，曾是世界最昂贵的商品之一，葡萄牙与荷兰为此发动战争。",
    flow: ["摩鹿加 → 马六甲 → 古里 → 欧洲"],
    culture: "1621年荷兰人屠杀班达岛居民以垄断丁香贸易。"
  },
  // 瓷器
  { id: "porcelain",  cat: "ceramic", icon: "🏺", name: "瓷器", en: "Porcelain",
    origin: "中国", tags: ["中国名片", "青白瓷"],
    desc: "\"China\" 一词即来源于此。唐宋青瓷、元青花沿着海陆两路远销至东非与欧洲。",
    flow: ["景德镇 → 泉州/广州 → 东南亚 → 中东 → 欧洲"],
    culture: "元青花的蓝色颜料（钴蓝）正是从波斯进口。"
  },
  { id: "sancai",     cat: "ceramic", icon: "🫖", name: "唐三彩", en: "Sancai",
    origin: "中国", tags: ["盛唐", "陪葬器"],
    desc: "黄绿白三色釉陶，骆驼与胡人俑生动再现了丝路商队。大量实物出土于伊拉克与埃及。",
    flow: ["长安 → 巴格达 → 福斯塔特"],
    culture: "埃及福斯塔特遗址出土万片唐三彩。"
  },
  // 玉石宝石
  { id: "jade",       cat: "gem", icon: "💚", name: "和田玉", en: "Hetian Jade",
    origin: "西域于阗", tags: ["君子之德", "皇家玉料"],
    desc: "\"玉出昆冈\"。和田玉自新石器时代即东传中原，殷墟妇好墓已出土大量和田玉。",
    flow: ["和田 → 敦煌 → 长安 → 洛阳"],
    culture: "儒家赋予玉以\"仁、义、智、勇、洁\"五德。"
  },
  { id: "lapis",      cat: "gem", icon: "💙", name: "青金石", en: "Lapis Lazuli",
    origin: "阿富汗巴达赫尚", tags: ["蓝色之王", "颜料"],
    desc: "最古老的宝石之一。研磨成群青颜料，用于中世纪欧洲宗教画与敦煌壁画。",
    flow: ["巴达赫尚 → 撒马尔罕 → 敦煌/巴格达"],
    culture: "米开朗琪罗曾花重金订购群青颜料。"
  },
  // 技术/文化品
  { id: "paper",      cat: "tech", icon: "📜", name: "造纸术", en: "Paper",
    origin: "中国", tags: ["四大发明", "知识载体"],
    desc: "公元105年蔡伦改进造纸术。751年怛罗斯之战后，阿拉伯人在撒马尔罕建立第一座伊斯兰纸厂。",
    flow: ["长安 → 撒马尔罕 → 巴格达 → 开罗 → 菲斯 → 欧洲"],
    culture: "纸张替代羊皮纸，书籍成本骤降，推动了百年翻译运动与文艺复兴。"
  },
  { id: "compass",    cat: "tech", icon: "🧭", name: "罗盘", en: "Compass",
    origin: "中国", tags: ["四大发明", "导航革命"],
    desc: "北宋沈括《梦溪笔谈》已记载磁针。12世纪经阿拉伯传入地中海，使远洋航海成为可能。",
    flow: ["宋代中国 → 阿拉伯 → 热那亚/威尼斯"],
    culture: "没有罗盘，就没有大航海时代。"
  },
  { id: "gunpowder",  cat: "tech", icon: "💥", name: "火药", en: "Gunpowder",
    origin: "中国", tags: ["四大发明", "战争革命"],
    desc: "唐代炼丹家偶然发现，宋代已用于军事。13世纪随蒙古西征传入伊斯兰世界，再入欧洲。",
    flow: ["宋 → 蒙古 → 伊斯兰 → 欧洲"],
    culture: "火药瓦解了欧洲的骑士与城堡秩序。"
  },
  { id: "glass",      cat: "tech", icon: "🔮", name: "玻璃", en: "Glass",
    origin: "两河流域/埃及", tags: ["西方奢侈品"],
    desc: "埃及与腓尼基的玻璃器沿丝路东传，唐代法门寺地宫出土了伊斯兰玻璃器。",
    flow: ["亚历山大/大马士革 → 长安"],
    culture: "玻璃与丝绸，是东西方相互仰望的奢侈品。"
  },
  // 农产品
  { id: "tea",        cat: "agri", icon: "🍵", name: "茶叶", en: "Tea",
    origin: "中国", tags: ["日常饮品", "茶马互市"],
    desc: "唐代陆羽著《茶经》，宋代成为海上丝路大宗商品。17世纪荷兰人将茶带入欧洲。",
    flow: ["福建 → 广州 → 马六甲 → 阿拉伯 → 欧洲"],
    culture: "茶塑造了英国下午茶与俄罗斯茶炊文化。"
  },
  { id: "wine",       cat: "agri", icon: "🍷", name: "葡萄酒", en: "Wine",
    origin: "中亚/波斯", tags: ["胡酒", "葡萄种植"],
    desc: "张骞从西域带回葡萄种子，唐太宗破高昌后获得马乳葡萄与酿酒法。",
    flow: ["高昌/撒马尔罕 → 长安 → 江南"],
    culture: "王翰《凉州词》\"葡萄美酒夜光杯\"。"
  },
  { id: "sugar",      cat: "agri", icon: "🍬", name: "蔗糖", en: "Sugar",
    origin: "印度/波斯", tags: ["甜蜜革命"],
    desc: "甘蔗原产印度，制糖技术在波斯成熟。10世纪传入埃及，十字军将其带回欧洲。",
    flow: ["印度 → 波斯 → 埃及 → 地中海"],
    culture: "蔗糖推动了加勒比种植园与奴隶贸易。"
  }
];

const GOODS_CATEGORIES = [
  { id: "all",     name: "全部" },
  { id: "textile", name: "🧵 纺织" },
  { id: "spice",   name: "🌶️ 香料" },
  { id: "ceramic", name: "🏺 瓷器" },
  { id: "gem",     name: "💎 宝石" },
  { id: "tech",    name: "🔧 技术" },
  { id: "agri",    name: "🌾 农产" }
];

const CULTURE = [
  { id: "buddhism", name: "佛教东传", icon: "☸️",
    origins: "印度 → 中亚 → 敦煌 → 中原",
    desc: "公元前3世纪孔雀王朝阿育王时期佛教开始外传，公元前后经中亚商人传入西域，东汉明帝时传入洛阳。",
    flow: ["印度", "犍陀罗", "于阗", "敦煌", "长安", "洛阳", "日本"]
  },
  { id: "islam", name: "伊斯兰教扩散", icon: "☪️",
    origins: "阿拉伯半岛 → 中亚 → 南亚 → 东南亚",
    desc: "7世纪伊斯兰势力席卷中东，阿拔斯王朝将学术与商业推向高峰。商人与苏菲派行者把信仰带到丝路尽头。",
    flow: ["麦加", "大马士革", "巴格达", "撒马尔罕", "喀什", "广州", "马六甲"]
  },
  { id: "nestorian", name: "景教入华", icon: "✝️",
    origins: "波斯 → 长安",
    desc: "基督教聂斯托利派在唐贞观年间传入，\"景教流行中国碑\"记录了阿罗本入华的历史。",
    flow: ["波斯", "撒马尔罕", "敦煌", "长安"]
  },
  { id: "manichaeism", name: "摩尼教", icon: "🌓",
    origins: "波斯 → 中亚 → 回鹘 → 江南",
    desc: "3世纪摩尼创立的二元论宗教，曾为回鹘汗国国教，唐代入华后在民间演变为明教。",
    flow: ["波斯", "撒马尔罕", "回鹘", "敦煌", "福建"]
  },
  { id: "art", name: "艺术风格融合", icon: "🎨",
    origins: "希腊化 → 犍陀罗 → 唐代 → 伊斯兰",
    desc: "亚历山大大帝带来的希腊化艺术与印度佛教结合，形成犍陀罗风格。此风格沿丝路进入敦煌，塑造了中国早期佛像。",
    flow: ["希腊", "犍陀罗", "于阗", "莫高窟", "龙门石窟"]
  },
  { id: "music", name: "胡乐胡舞", icon: "🎵",
    origins: "中亚 → 长安",
    desc: "盛唐宫廷盛行胡乐。胡旋舞、胡腾舞、拓枝舞皆来自中亚。琵琶、筚篥等乐器也源自西域。",
    flow: ["龟兹", "疏勒", "康国", "长安", "洛阳"]
  },
  { id: "science", name: "科学知识互传", icon: "📐",
    origins: "希腊 ↔ 波斯 ↔ 印度 ↔ 中国",
    desc: "阿拉伯百年翻译运动保存了希腊典籍。印度数字经阿拉伯改良后传入欧洲，成为今日的\"阿拉伯数字\"。",
    flow: ["希腊", "巴格达", "开罗", "撒马尔罕", "印度", "欧洲"]
  },
  { id: "disease", name: "瘟疫的流动", icon: "🦠",
    origins: "东亚 → 中亚 → 欧洲",
    desc: "14世纪黑死病沿商路从东亚经克里米亚传入欧洲，造成约2500万人死亡，改变了中世纪社会结构。",
    flow: ["东亚", "中亚", "克里米亚", "西西里", "整个欧洲"]
  }
];

const TIMELINE = [
  { year: "前138年", title: "张骞凿空",
    desc: "汉武帝派张骞出使西域，联络大月氏夹击匈奴。虽未达成军事目的，却打开了中国通往中亚的官方通道。",
    tag: "丝路开端" },
  { year: "前115年", title: "丝路初通",
    desc: "张骞第二次出使西域，带回葡萄、苜蓿、汗血马等，丝绸之路正式成型。",
    tag: "商贸开端" },
  { year: "97年", title: "班超经略西域",
    desc: "班超派甘英出使大秦（罗马），至波斯湾而还。中国官方首次抵达中东海岸。",
    tag: "西域都护" },
  { year: "67年", title: "白马驮经",
    desc: "汉明帝夜梦金人，遣使西域求法。迦叶摩腾、竺法兰以白马驮经像至洛阳，建白马寺。",
    tag: "佛教入华" },
  { year: "651年", title: "大食通使",
    desc: "阿拉伯帝国遣使长安，伊斯兰教开始进入中国。此后广州、泉州设蕃坊。",
    tag: "伊斯兰入华" },
  { year: "751年", title: "怛罗斯之战",
    desc: "唐与阿拔斯王朝在怛罗斯交战。造纸术通过战俘传入阿拉伯世界，最终走向欧洲。",
    tag: "技术西传" },
  { year: "813-833年", title: "百年翻译运动",
    desc: "哈里发马蒙在巴格达建立智慧之家，大量希腊、波斯、印度典籍被译为阿拉伯语。",
    tag: "知识复兴" },
  { year: "1271年", title: "马可·波罗东游",
    desc: "威尼斯商人马可·波罗沿陆路抵达元大都，在中国生活17年。其游记激发欧洲对东方的向往。",
    tag: "游记时代" },
  { year: "1275年", title: "伊本·白图泰",
    desc: "摩洛哥旅行家伊本·白图泰游历非洲、中东、中亚、印度、中国，著《旅途列国奇观录》。",
    tag: "环球旅行" },
  { year: "1405-1433年", title: "郑和下西洋",
    desc: "郑和率宝船队七下西洋，最远抵达东非。展示了海上丝绸之路的鼎盛。",
    tag: "海丝鼎盛" },
  { year: "1453年", title: "君士坦丁堡陷落",
    desc: "奥斯曼帝国攻陷君士坦丁堡，传统丝路被截断。欧洲人被迫寻找海上新航路。",
    tag: "陆丝衰落" },
  { year: "1498年", title: "达·伽马抵达古里",
    desc: "葡萄牙人达·伽马绕过好望角抵达印度古里，开辟欧洲直达东方的海上航路，香料贸易格局骤变。",
    tag: "大航海" },
  { year: "2013年", title: "一带一路倡议",
    desc: "中国提出共建\"丝绸之路经济带\"和\"21世纪海上丝绸之路\"，古老商路在新时代焕发新生。",
    tag: "新纪元" }
];
