// The mod's own texts in the 13 languages of the game. The log stays in English.
// The index is the game's language number (GET_CURRENT_LANGUAGE): 0 English ... 12 Simplified Chinese.
// {1} and {2} are the numbers, so each language can put them where it needs them.
// Words follow the game's own terms where they are known (satchel, crafting). Corrections from native speakers are welcome.
#pragma once
#include <cstring>
#include <string>

namespace cq {

enum class Msg { Amount, Stop, Crafting, NoRoom, Done, StoppedAfter, LeftCrafting, NoMaterials, SatchelFull, NoReaction, TimedOut, Count };
constexpr int kLanguages = 13, kMsgs = static_cast<int>(Msg::Count);

// The code the ini file uses for each language number.
inline const char* LanguageCode(int language) {
    static const char* codes[kLanguages] = {"en", "fr", "de", "it", "es", "pt", "pl", "ru", "ko", "zh-tw", "ja", "es-mx", "zh-cn"};
    return language >= 0 && language < kLanguages ? codes[language] : "en";
}

// -1 for "auto" or a code that is not known.
inline int LanguageFromCode(const char* code) {
    for (int i = 0; i < kLanguages; ++i) if (_stricmp(code, LanguageCode(i)) == 0) return i;
    return -1;
}

inline const char* Tr(int language, Msg msg) {
    static const char* const t[kLanguages][kMsgs] = {
        {   // 0 English
            "Amount: {1}", "Stop", "Crafting {1} of {2}", "No materials or satchel room for more", "Done", "Stopped after this one",
            "Stopped: left crafting", "Stopped: no materials or satchel full", "Stopped: satchel full",
            "Stopped: the game did not react", "Stopped: timed out"},
        {   // 1 French
            "Quantité : {1}", "Arrêter", "Fabrication {1} sur {2}", "Plus de matériaux ou de place dans la sacoche", "Terminé",
            "Arrêt après celui-ci", "Arrêté : fabrication quittée", "Arrêté : plus de matériaux ou sacoche pleine",
            "Arrêté : sacoche pleine", "Arrêté : le jeu n'a pas réagi", "Arrêté : délai dépassé"},
        {   // 2 German
            "Menge: {1}", "Stopp", "Herstellen {1} von {2}", "Keine Materialien oder kein Platz mehr in der Tasche", "Fertig",
            "Stopp nach diesem", "Gestoppt: Herstellen verlassen", "Gestoppt: keine Materialien oder Tasche voll",
            "Gestoppt: Tasche voll", "Gestoppt: das Spiel hat nicht reagiert", "Gestoppt: Zeit abgelaufen"},
        {   // 3 Italian
            "Quantità: {1}", "Ferma", "Creazione {1} di {2}", "Niente materiali o spazio nella bisaccia per altri", "Fatto",
            "Fermo dopo questo", "Fermato: creazione abbandonata", "Fermato: niente materiali o bisaccia piena",
            "Fermato: bisaccia piena", "Fermato: il gioco non ha risposto", "Fermato: tempo scaduto"},
        {   // 4 Spanish (Spain)
            "Cantidad: {1}", "Detener", "Fabricando {1} de {2}", "No hay materiales ni espacio en el zurrón para más", "Hecho",
            "Se detendrá tras este", "Detenido: has dejado de fabricar", "Detenido: sin materiales o zurrón lleno",
            "Detenido: zurrón lleno", "Detenido: el juego no respondió", "Detenido: tiempo agotado"},
        {   // 5 Portuguese (Brazil)
            "Quantidade: {1}", "Parar", "Fabricando {1} de {2}", "Sem materiais ou espaço na bolsa para mais", "Concluído",
            "Parando após este", "Parado: saiu da fabricação", "Parado: sem materiais ou bolsa cheia",
            "Parado: bolsa cheia", "Parado: o jogo não respondeu", "Parado: tempo esgotado"},
        {   // 6 Polish
            "Ilość: {1}", "Zatrzymaj", "Wytwarzanie {1} z {2}", "Brak materiałów lub miejsca w torbie na więcej", "Gotowe",
            "Zatrzymanie po tym przedmiocie", "Zatrzymano: przerwano wytwarzanie", "Zatrzymano: brak materiałów lub pełna torba",
            "Zatrzymano: pełna torba", "Zatrzymano: gra nie zareagowała", "Zatrzymano: przekroczono czas"},
        {   // 7 Russian
            "Количество: {1}", "Стоп", "Изготовление: {1} из {2}", "Нет материалов или места в сумке", "Готово",
            "Остановка после этого предмета", "Остановлено: вы прекратили изготовление", "Остановлено: нет материалов или сумка полна",
            "Остановлено: сумка полна", "Остановлено: игра не ответила", "Остановлено: время вышло"},
        {   // 8 Korean
            "수량: {1}", "중지", "제작 중 {1}/{2}", "재료나 가방 공간이 부족합니다", "완료",
            "이번 제작 후 중지", "중지됨: 제작을 그만둠", "중지됨: 재료 부족 또는 가방이 가득 참",
            "중지됨: 가방이 가득 참", "중지됨: 게임이 반응하지 않음", "중지됨: 시간 초과"},
        {   // 9 Traditional Chinese
            "數量：{1}", "停止", "製作中 {1}/{2}", "材料或背包空間不足", "完成",
            "做完這個後停止", "已停止：離開了製作", "已停止：材料不足或背包已滿",
            "已停止：背包已滿", "已停止：遊戲沒有回應", "已停止：逾時"},
        {   // 10 Japanese
            "数量: {1}", "中止", "作成中 {1}/{2}", "素材かサッチェルの空きが足りません", "完了",
            "これで中止します", "中止: 作成をやめました", "中止: 素材不足またはサッチェルが満杯",
            "中止: サッチェルが満杯", "中止: ゲームが反応しませんでした", "中止: タイムアウト"},
        {   // 11 Spanish (Latin America)
            "Cantidad: {1}", "Detener", "Fabricando {1} de {2}", "No hay materiales ni espacio en el morral para más", "Listo",
            "Se detendrá después de este", "Detenido: dejaste de fabricar", "Detenido: sin materiales o morral lleno",
            "Detenido: morral lleno", "Detenido: el juego no respondió", "Detenido: se acabó el tiempo"},
        {   // 12 Simplified Chinese
            "数量：{1}", "停止", "制作中 {1}/{2}", "材料或背包空间不足", "完成",
            "做完这个后停止", "已停止：离开了制作", "已停止：材料不足或背包已满",
            "已停止：背包已满", "已停止：游戏没有响应", "已停止：超时"},
    };
    const int l = language >= 0 && language < kLanguages ? language : 0;
    const int m = static_cast<int>(msg);
    return m >= 0 && m < kMsgs ? t[l][m] : "";
}

// Puts the numbers in place of {1} and {2}.
inline std::string Format(const char* pattern, int first, int second = 0) {
    std::string out;
    for (const char* p = pattern; *p; ++p) {
        if (p[0] == '{' && (p[1] == '1' || p[1] == '2') && p[2] == '}') {
            out += std::to_string(p[1] == '1' ? first : second);
            p += 2;
        } else {
            out += *p;
        }
    }
    return out;
}

}  // namespace cq
