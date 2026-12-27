// Only in the Bulk version (CQ_BULK), a separate download; the default CampfireQueue.asi is built without this file.
// The game makes the first item with its own animation. Then the mod takes the materials for the rest, adds them and counts them as
// the game counted the first one (ADR-007). When anything is not as expected it does nothing, and they are made one by one.
// Included by main.cpp inside its namespace, after Log, Invoke, Hash and Room.
#pragma once

namespace bulk {

constexpr UINT32 Joaat(const char* text) { return Hash(text); }

struct Material { UINT32 item; int count; };

// What one craft costs, as the scripts read it. cost is the recipe's eCost, such as COST_CRAFTING_FIRE.
std::vector<Material> Cost(UINT32 item, UINT32 cost) {
    UINT64 data[64] = {};
    data[4] = 15;               // array sizes the scripts set before the call
    data[36] = 10;
    std::vector<Material> list;
    if (!Invoke<int>(0x74F7928816E4E181, item, cost, &data[0])) return list;                     // _ITEMDATABASE_FILLOUT_ACQUIRE_COST
    const int count = std::clamp(static_cast<int>(data[3]), 0, 15);
    for (int i = 0; i < count; ++i) list.push_back({static_cast<UINT32>(data[5 + i * 2]), static_cast<int>(data[6 + i * 2])});
    return list;
}

UINT32 Type(UINT32 item) {
    UINT64 info[16] = {};
    return Invoke<int>(0xFE90ABBCBFDC13B2, item, &info[0]) ? static_cast<UINT32>(info[2]) : 0;   // ITEMDATABASE_FILLOUT_ITEM_INFO
}
bool HasTag(UINT32 item, const char* tag) { return Invoke<int>(0xFF5FB5605AD56856, item, Joaat(tag), 1120943070) != 0; }   // _ITEMDATABASE_DOES_ITEM_HAVE_TAG

// Ammunition and thrown weapons are on the player and not in the satchel. 0 for everything else.
UINT32 AmmoOf(UINT32 item) {
    if (Type(item) == Joaat("WEAPON")) return Invoke<UINT32>(0x5C2EA6C44F515F34, item);          // _GET_AMMO_TYPE_FOR_WEAPON
    return Invoke<int>(0x1F7977C9101F807F, item) ? item : 0;                                     // _IS_AMMO_VALID
}

// The statistic the game keeps for each herb used in a recipe, from the script's own lists.
constexpr UINT32 kHerbs[][2] = {
    {Joaat("CONSUMABLE_HERB_GINSENG"), Joaat("HERB_ALASKAN_GINSENG")},
    {Joaat("CONSUMABLE_HERB_BAY_BOLETE"), Joaat("HERB_BAY_BOLETE")},
    {Joaat("CONSUMABLE_HERB_BLACK_BERRY"), Joaat("HERB_BLACK_BERRY")},
    {Joaat("CONSUMABLE_HERB_CURRANT"), Joaat("HERB_BLACK_CURRANT")},
    {Joaat("CONSUMABLE_HERB_BURDOCK_ROOT"), Joaat("HERB_BURDOCK_ROOT")},
    {Joaat("CONSUMABLE_HERB_CHANTERELLES"), Joaat("HERB_CHANTERELLES")},
    {Joaat("CONSUMABLE_HERB_COMMON_BULRUSH"), Joaat("HERB_COMMON_BULRUSH")},
    {Joaat("CONSUMABLE_HERB_CREEPING_THYME"), Joaat("HERB_CREEPING_THYME")},
    {Joaat("CONSUMABLE_HERB_ENGLISH_MACE"), Joaat("HERB_ENGLISH_MACE")},
    {Joaat("CONSUMABLE_HERB_EVERGREEN_HUCKLEBERRY"), Joaat("HERB_EVERGREEN_HUCKLEBERRY")},
    {Joaat("CONSUMABLE_HERB_INDIAN_TOBACCO"), Joaat("HERB_INDIAN_TOBACCO")},
    {Joaat("CONSUMABLE_HERB_MILKWEED"), Joaat("HERB_MILKWEED")},
    {Joaat("CONSUMABLE_HERB_OLEANDER_SAGE"), Joaat("HERB_OLEANDER_SAGE")},
    {Joaat("CONSUMABLE_HERB_OREGANO"), Joaat("HERB_OREGANO")},
    {Joaat("CONSUMABLE_HERB_PARASOL_MUSHROOM"), Joaat("HERB_PARASOL_MUSHROOM")},
    {Joaat("CONSUMABLE_HERB_PRAIRIE_POPPY"), Joaat("HERB_PRAIRIE_POPPY")},
    {Joaat("CONSUMABLE_HERB_RAMS_HEAD"), Joaat("HERB_RAMS_HEAD")},
    {Joaat("CONSUMABLE_HERB_RED_RASPBERRY"), Joaat("HERB_RED_RASPBERRY")},
    {Joaat("CONSUMABLE_HERB_SAGE"), Joaat("HERB_RED_SAGE")},
    {Joaat("CONSUMABLE_HERB_VANILLA_FLOWER"), Joaat("HERB_VANILLA_FLOWER")},
    {Joaat("CONSUMABLE_HERB_VIOLET_SNOWDROP"), Joaat("HERB_VIOLET_SNOWDROP")},
    {Joaat("CONSUMABLE_HERB_WILD_CARROTS"), Joaat("HERB_WILD_CARROTS")},
    {Joaat("CONSUMABLE_HERB_WILD_FEVERFEW"), Joaat("HERB_WILD_FEVERFEW")},
    {Joaat("CONSUMABLE_HERB_WILD_MINT"), Joaat("HERB_WILD_MINT")},
    {Joaat("CONSUMABLE_HERB_WINTERGREEN_BERRY"), Joaat("HERB_WINTERGREEN_BERRY")},
    {Joaat("CONSUMABLE_HERB_YARROW"), Joaat("HERB_YARROW")},
    {Joaat("PROVISION_RO_FLOWER_ACUNAS_STAR"), Joaat("HERB_ACUNAS_STAR_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_CIGAR"), Joaat("HERB_CIGAR_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_CLAMSHELL"), Joaat("HERB_CLAMSHELL_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_DRAGONS"), Joaat("HERB_DRAGONS_MOUTH_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_GHOST"), Joaat("HERB_GHOST_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_LADY_OF_NIGHT"), Joaat("HERB_LADY_OF_NIGHT_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_LADY_SLIPPER"), Joaat("HERB_LADY_SLIPPER_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_MOCCASIN"), Joaat("HERB_MOCCASIN_FLOWER_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_NIGHT_SCENTED"), Joaat("HERB_NIGHT_SCENTED_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_QUEENS"), Joaat("HERB_QUEENS_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_RAT_TAIL"), Joaat("HERB_RAT_TAIL_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_SPARROWS"), Joaat("HERB_SPARROWS_EGG_ORCHID")},
    {Joaat("PROVISION_RO_FLOWER_SPIDER"), Joaat("HERB_SPIDER_ORCHID")},
};

int InventoryId() { return Invoke<int>(0x7C7E4AB748EA3B07) ? 5 : 1; }                            // _INVENTORY_IS_USING_BACKUP_INVENTORY
int Player() { return Invoke<int>(0x096275889B8E0EE0); }                                         // PLAYER_PED_ID

bool AddToSatchel(UINT32 item, int count) {
    UINT64 none[8] = {}, owner[8] = {}, added[8] = {};
    Invoke<int>(0x886DFD3E185C8A89, InventoryId(), &none[0], Joaat("CHARACTER"), Joaat("SLOTID_NONE"), &owner[0]);      // INVENTORY_GET_GUID_FROM_ITEMID
    if (!Invoke<int>(0xB881CA836CC4B6D4, &owner[0])) return false;                               // _INVENTORY_IS_GUID_VALID
    return Invoke<int>(0xCB5D11F9508A928D, InventoryId(), &added[0], &owner[0], item, Joaat("SLOTID_SATCHEL"), count,
                       Joaat("ADD_REASON_DEFAULT")) != 0;                                        // _INVENTORY_ADD_ITEM_WITH_GUID
}

// A number the game keeps, watched while crafting.
struct Value {
    enum Kind { Satchel, Ammo, Stat, Global, GlobalFloat } kind;
    std::string name;
    UINT32 a = 0, b = 0;        // item, stat id (base and permutation) or global
    double before = 0, now = 0;

    double Read() const {
        switch (kind) {
        case Satchel: return Invoke<int>(0xE787F05DFC977BDE, InventoryId(), a, false);           // _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID
        case Ammo: return Invoke<int>(0x39D22031557946C1, Player(), a);                          // GET_PED_AMMO_BY_TYPE
        case Stat: {
            UINT64 id[2] = {a, b}, value = 0;
            if (!Invoke<int>(0x767FBC2AC802EF3E, &id[0], &value)) return -1;                     // STAT_ID_GET_INT
            return static_cast<int>(value);
        }
        case Global: case GlobalFloat: {
            const UINT64* at = getGlobalPtr(static_cast<int>(a));
            if (!at) return -1;
            float real;
            std::memcpy(&real, at, sizeof(real));
            return kind == Global ? static_cast<int>(*at) : real;
        }
        }
        return -1;
    }
    // Adds or takes that many of an item, ammunition or statistic. Returns how much it really changed.
    // hold runs a frame, for when the game is not done at once.
    template <class Hold> int Change(int by, Hold hold) const {
        if (!by) return 0;
        const double old = Read();
        const UINT32 used = Joaat("REMOVE_REASON_USED");
        if (kind == Satchel && by > 0) AddToSatchel(a, by);
        else if (kind == Satchel) Invoke<int>(0xB4158C8C9A3B5DCE, InventoryId(), a, -by, used);  // _INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID
        else if (kind == Ammo && by > 0) Invoke<void>(0x106A811C6D3035F3, Player(), a, by, Joaat("ADD_REASON_DEFAULT"));  // _ADD_AMMO_TO_PED_BY_TYPE
        else if (kind == Ammo) Invoke<void>(0xB6CFEC32E3742779, Player(), a, -by, used);         // _REMOVE_AMMO_FROM_PED_BY_TYPE
        else if (kind == Stat) {
            UINT64 id[2] = {a, b};
            if (by > 0) Invoke<int>(0x6A0184E904CDF25E, &id[0], by);                             // _STAT_ID_INCREMENT_INT
            else Invoke<int>(0xBD861AE8A5181ED7, &id[0], -by);                                   // _STAT_ID_DECREMENT_INT
        }
        for (int i = 0; i < 30 && kind != Stat && Read() == old; ++i) hold();
        return static_cast<int>(Read() - old);
    }
};

// Global_40.f_11095 in the scripts: f_11 is an array (count first) of the experience for health, stamina and Dead Eye, and f_56 the
// player's bonus on Dead Eye. Global_1347477.f_182 is a factor on all of it.
constexpr UINT32 kXpSize = 40 + 11095 + 11, kXpDeadEye = kXpSize + 1 + 2, kXpBonus = 40 + 11095 + 56, kXpFactor = 1347477 + 182;

// The game's own notice at the right, "Apple", has just been posted for the first one. This puts the notice the game shows for
// several, "5x Apple", in its place, built the way the scripts build it. The same as in Bulk Buy.
class Notice {
public:
    // At once, before the game has drawn its own.
    void Made(UINT32 item, int count) {
        item_ = item;
        count_ = count;
        frames_ = 0;
        again_ = false;
        Replace();
    }

    // If the game's notice shows all the same, it is replaced once more.
    void Update(int time) {
        if (!count_) return;
        const int now = Current();
        if (now && now != posted_ && !again_) {
            again_ = true;
            Log(time, "bulk: another notice %08X is shown, replaced once more", now);
            Replace();
        } else if (++frames_ >= 15) {
            Log(time, "bulk: notice %08X for %d, shown now: %08X", posted_, count_, now);
            count_ = 0;
        }
    }

private:
    static constexpr int kChannel = 7;                               // the notices at the right; the id of one is 7 << 16 and a number
    static constexpr UINT64 kVarString = 0xFA925AC00EB830B9;

    static int Current() { return Invoke<int>(0xC17F69E1418CD11F, kChannel); }                   // UI_FEED_GET_CURRENT_MESSAGE
    void Replace() {
        Invoke<void>(0xDD1232B332CBB9E7, kChannel, true, false);                                 // UI_FEED_CLEAR_CHANNEL
        posted_ = Post();
    }
    int Post() const {
        // The item's picture for the inventory: entries of name, dictionary and kind.
        UINT64 ui[128] = {};
        ui[2] = 5;
        ui[18] = 8;
        const char *picture = "_PLACEHOLDER", *dictionary = "inventory_items";
        const UINT32 kind = Type(item_) == Joaat("AMMO") ? Joaat("AMMO_TYPES") : Joaat("INVENTORY");
        if (Invoke<int>(0xB86F7CC2DC67AC60, item_, &ui[0])) {                                    // _ITEMDATABASE_FILLOUT_UI_DATA
            for (int i = 0; i < 5; ++i) {
                const char* name = reinterpret_cast<const char*>(ui[3 + i * 3]);
                const char* from = reinterpret_cast<const char*>(ui[4 + i * 3]);
                if (!name || !*name || !from || !*from || static_cast<UINT32>(ui[5 + i * 3]) != kind) continue;
                if (Joaat(from) == Joaat("UI_ITEMVIEWER")) continue;
                picture = name;
                dictionary = from;
                break;
            }
        }
        // Yellow for the items the game calls overpowered, white for the rest, as the scripts do.
        const UINT32 colour = Invoke<int>(0x337F88E3A063995F, item_) ? Joaat("COLOR_RPG_SPECIAL_1") : Joaat("COLOR_PURE_WHITE");   // _ITEMDATABASE_IS_OVERPOWERED_ITEM
        const char* name = Invoke<const char*>(kVarString, 0, item_);
        const char* text = Invoke<const char*>(kVarString, 10, "ITEM_GET_PUMP_MULT", name, count_);
        text = Invoke<const char*>(kVarString, 42, "COLOR_STRING", Invoke<const char*>(0xBCC2CFADEA1AEA6C, colour), text);
        UINT64 setup[16] = {450}, data[16] = {};
        const char *sounds = "Transaction_Feed_Sounds", *sound = "Transaction_Positive";
        std::memcpy(&setup[1], &sounds, 8);
        std::memcpy(&setup[2], &sound, 8);
        std::memcpy(&data[1], &text, 8);
        std::memcpy(&data[2], &dictionary, 8);
        data[3] = Joaat(picture);
        data[5] = colour;
        return Invoke<int>(0xB249EBCB30DD88E0, &setup[0], &data[0], true);                       // _UI_FEED_POST_SAMPLE_TOAST_RIGHT
    }

    UINT32 item_ = 0;
    int count_ = 0, frames_ = 0, posted_ = 0;
    bool again_ = false;
};

constexpr int kDeadEye = 2, kXpMost = 1100;     // the attribute, and where its last level begins: the game gives no more from there

// Follows one visit from the recipe menu until the crafting ends, logs every number that changes, and makes the rest.
class Watch {
public:
    // In the recipe menu: notes the numbers from before the first craft, since food takes its materials at once.
    void Menu(int item, const std::vector<int>& costs, int now, int real) {
        pending_ = false;
        paid_.clear();
        if (running_ && !told_) Summary(now);
        running_ = false;
        if (real < next_ && item == item_ && costs == costs_) return;
        next_ = real + 100;
        if (item != item_ || costs != costs_) Select(item, costs);
        for (Value& v : values_) v.before = v.now = v.Read();
    }

    // rest: whether more than this one is to be made in one go.
    void Start(int now, int amount, bool rest) {
        if (!item_) return;
        running_ = true;
        pending_ = rest;
        madeAt_ = 0;
        told_ = false;
        quietSince_ = now;
        Log(now, "bulk: item %08X, type %08X, ammunition %08X, amount %d%s%s", item_, Type(item_), AmmoOf(item_), amount,
            HasTag(item_, "CI_TAG_ITEM_THROWN") ? ", thrown" : "", HasTag(item_, "CI_TAG_ITEM_MULTIPLE_USES") ? ", multiple uses" : "");
        UINT64 modifiers[12] = {};
        modifiers[1] = 10;
        if (Invoke<int>(0x4EB37AAB79AB0C48, item_, &modifiers[0]) && modifiers[0])               // _ITEMDATABASE_GET_ITEM_PRICE_MODIFIERS
            Log(now, "bulk: %d price modifiers", static_cast<int>(modifiers[0]));
        for (const int cost : costs_)
            for (const Material& m : Cost(item_, cost)) Log(now, "bulk: cost %08X takes %d of %08X (type %08X)", cost, m.count, m.item, Type(m.item));
        for (const Value& v : values_) Log(now, "bulk: before: %s = %g", v.name.c_str(), v.before);
        const Value size{Value::Global, "", kXpSize}, factor{Value::Global, "", kXpFactor}, factorFloat{Value::GlobalFloat, "", kXpFactor};
        Log(now, "bulk: experience: %g kinds, bonus %g, factor %g (as a float %g)", size.Read(), Bonus(), factor.Read(), factorFloat.Read());
        Changes(now, "at the start");
    }

    // Every frame outside the menu. Sums up when nothing has been going on for three seconds, and again if more is made after that.
    // over: the game's crafting script has ended.
    void Frame(bool working, bool over, const char* phase, int now) {
        notice_.Update(now);
        if (!running_) return;
        if (Changes(now, phase) || working) { quietSince_ = now; told_ = false; }
        if (now - quietSince_ <= 3000) return;
        if (!told_) Summary(now);
        told_ = true;
        if (over) running_ = false;
    }

    // The first one is being made, and the rest are to come.
    bool Pending() const { return pending_; }
    void Cancel() { pending_ = false; }

    // The rest have been made in one go, and there are no materials for another.
    bool UsedUp() const {
        return !paid_.empty() && std::any_of(paid_.begin(), paid_.end(), [&](const Material& m) { return Find(Name("material", m.item))->Read() < m.count; });
    }

    // Makes the rest as soon as the first one is there. Returns how many it made; 0 while waiting, or when they must be made one by one.
    template <class Hold> int MakeRest(int rest, int now, Hold hold) {
        if (!pending_ || Gone("MADE") < 1) return 0;
        const int gain = static_cast<int>(Gone(Name("item", item_)));
        if (!madeAt_) madeAt_ = now;
        if (gain < 1 && now - madeAt_ < 500) return 0;
        pending_ = false;
        const auto alone = [&](const char* why) { Log(now, "bulk: one by one: %s", why); return 0; };
        if (Gone("MADE") != 1) return alone("more than one was made");
        if (gain < 1) return alone("the first one did not end up in the satchel");
        const Value& item = *Find(Name("item", item_));
        if (item.kind == Value::Satchel && !Invoke<int>(0x780C5B9AE2819807, item_, Joaat("SLOTID_SATCHEL"))) return alone("it does not go in the satchel");   // _INVENTORY_FITS_SLOT_ID

        // What the first one really took must be what a cost list says, and all of it from the satchel.
        std::vector<Material> paid;
        for (const int cost : costs_) {
            const std::vector<Material> list = Cost(item_, cost);
            const auto count = [&](const std::string& name) { int n = 0; for (const Material& m : list) if (Name("material", m.item) == name) n += m.count; return n; };
            if (paid.empty() && !list.empty() && std::all_of(values_.begin(), values_.end(), [&](const Value& v) { return v.name.rfind("material", 0) != 0 || v.now - v.before == -count(v.name); }))
                paid = list;
        }
        if (paid.empty()) return alone("the materials did not come from the satchel as the cost list says");
        for (size_t i = 0; i < paid.size(); ++i)
            for (size_t j = i + 1; j < paid.size(); ++j) if (paid[i].item == paid[j].item) return alone("a material is listed twice");
        for (const Material& m : paid) {
            if (m.count < 1) return alone("a material without an amount");
            rest = (std::min)(rest, static_cast<int>(Find(Name("material", m.item))->Read()) / m.count);
        }
        if (rest < 1) return alone("no materials for more in the satchel");
        // The menu's number has said that there is room; never add more than there is, should it be wrong.
        const int room = Room(item_);
        if (room >= 0 && room / gain < rest) {
            Log(now, "bulk: room for %d only", room);
            rest = room / gain;
            if (rest < 1) return alone("no room for more");
        }

        // The items first and then the materials for those that arrived, so nothing can be lost.
        const int arrived = item.Change(rest * gain, hold);
        const int made = (std::max)(0, arrived / gain);
        if (made < 1) return alone("the game refused to add more");
        if (arrived > made * gain) item.Change(made * gain - arrived, hold);
        std::vector<std::pair<const Value*, int>> taken;
        for (const Material& m : paid) {
            const Value* v = Find(Name("material", m.item));
            taken.push_back({v, -v->Change(-m.count * made, hold)});
            if (taken.back().second == m.count * made) continue;
            for (const auto& [back, count] : taken) back->Change(count, hold);
            item.Change(-made * gain, hold);
            return alone("the game refused to take the materials; everything was put back");
        }
        // Counted as the game counted the first one, minus what the game may have counted itself by now.
        for (const Value& v : values_)
            if (v.kind == Value::Stat && v.now != v.before) v.Change(static_cast<int>(v.now + (v.now - v.before) * made - v.Read()), hold);
        const int xp = Experience(made, now);
        paid_ = paid;
        notice_.Made(item_, (made + 1) * gain);
        Log(now, "bulk: %d more in one go, experience %+d", made, xp);
        return made;
    }

private:
    // The experience the first one gave, for each of the others, until the last level. Only when the number the scripts keep and
    // the game's own agree, so a wrong place is never written.
    int Experience(int made, int now) {
        const Value xp{Value::GlobalFloat, "", kXpDeadEye};
        const double each = Gone("Dead Eye experience"), old = xp.Read();
        if (each <= 0) return 0;
        const int points = Invoke<int>(0x219DA04BAA9CB065, Player(), kDeadEye);                  // GET_ATTRIBUTE_POINTS
        if (Value{Value::Global, "", kXpSize}.Read() != 23 || points != static_cast<int>(old) || each > 20) {
            Log(now, "bulk: no experience for the rest: %g each, %g kept, %d in the game", each, old, points);
            return 0;
        }
        double total = old;
        for (int i = 0; i < made && total < kXpMost; ++i) total += each;
        const float real = static_cast<float>(total);
        Invoke<void>(0x09A59688C26D88DF, Player(), kDeadEye, static_cast<int>(real));            // SET_ATTRIBUTE_POINTS
        std::memcpy(getGlobalPtr(static_cast<int>(kXpDeadEye)), &real, sizeof(real));
        return static_cast<int>(total - old);
    }
    const Value* Find(const std::string& name) const {
        for (const Value& v : values_) if (v.name == name) return &v;
        return nullptr;
    }
    static double Bonus() { return Value{Value::GlobalFloat, "", kXpBonus}.Read(); }

    static std::string Name(const char* text, UINT32 item) {
        char out[64];
        snprintf(out, sizeof(out), "%s %08X", text, item);
        return out;
    }
    void Watched(const char* text, UINT32 item) {
        const UINT32 ammo = AmmoOf(item);
        const std::string name = Name(text, item);
        if (std::any_of(values_.begin(), values_.end(), [&](const Value& v) { return v.name == name; })) return;
        values_.push_back({ammo ? Value::Ammo : Value::Satchel, name, ammo ? ammo : item});
    }
    void Select(int item, const std::vector<int>& costs) {
        item_ = item;
        costs_ = costs;
        values_.clear();
        if (!item) return;
        Watched("item", item);
        for (const int cost : costs)
            for (const Material& m : Cost(item, cost)) {
                Watched("material", m.item);
                for (const auto& [herb, stat] : kHerbs)
                    if (herb == m.item && !Find(Name("USED_IN_RECIPE", stat))) values_.push_back({Value::Stat, Name("USED_IN_RECIPE", stat), Joaat("USED_IN_RECIPE"), stat});
            }
        const UINT32 type = Joaat("MADE_RECIPE_TYPE"), crafted = Joaat("ITEMS_CRAFTED");
        values_.push_back({Value::Stat, "MADE", Joaat("MADE"), static_cast<UINT32>(item)});
        values_.push_back({Value::Stat, "ITEMS_CRAFTED", crafted, 0});
        values_.push_back({Value::Stat, "ITEMS_CRAFTED (second place)", 0, crafted});            // where the decompiled script puts it
        for (const char* kind : {"FOOD", "AMMO", "HORSE_CARE", "REMEDIES", "WEAPONS", "HUNTING"})
            values_.push_back({Value::Stat, std::string("MADE_RECIPE_TYPE ") + kind, type, Joaat(kind)});
        for (const char* kind : {"MEDICINE_ITEMS", "DEADEYE_ITEMS", "MEDICINE_AND_DEADEYE_ITEMS", "LOCK_BREAKER_ITEMS"})
            values_.push_back({Value::Stat, kind, Joaat(kind), 0});
        values_.push_back({Value::GlobalFloat, "Dead Eye experience", kXpDeadEye});
    }
    bool Changes(int now, const char* phase) {
        bool changed = false;
        for (Value& v : values_) {
            const double value = v.Read();
            if (value == v.now) continue;
            Log(now, "bulk: %s %g -> %g (%s)", v.name.c_str(), v.now, value, phase);
            v.now = value;
            changed = true;
        }
        return changed;
    }
    double Gone(const std::string& name) const {
        const Value* v = Find(name);
        return v ? v->now - v->before : 0;
    }
    void Summary(int now) const {
        const int made = static_cast<int>(Gone("MADE"));
        std::string materials;
        for (const int cost : costs_) {
            const std::vector<Material> list = Cost(item_, cost);
            const bool match = !list.empty() && std::all_of(list.begin(), list.end(), [&](const Material& m) { return Gone(Name("material", m.item)) == -m.count * made; });
            materials += Name(match ? ", as expected for cost" : ", NOT as expected for cost", cost);
        }
        const double factor = Value{Value::Global, "", kXpFactor}.Read();
        Log(now, "bulk: in all: made %d, item %+g%s, Dead Eye experience %+g (%+g each by the script)", made, Gone(Name("item", item_)),
            materials.c_str(), Gone("Dead Eye experience"), std::round((1 + Bonus()) * factor));
    }

    std::vector<Value> values_;
    std::vector<int> costs_;
    Notice notice_;
    std::vector<Material> paid_;                // what one takes, once the rest have been made
    int item_ = 0, next_ = 0, quietSince_ = 0, madeAt_ = 0;
    bool running_ = false, told_ = false, pending_ = false;
};

}  // namespace bulk
