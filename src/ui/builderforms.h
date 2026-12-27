#ifndef BUILDERFORMS_H
#define BUILDERFORMS_H

class Campaign;
class QWidget;

// The forms of the campaign builder. Each one opens a window, adds what was filled in to the
// campaign and returns true, or returns false if it was cancelled.
bool AddBiomeForm(QWidget* parent, Campaign& campaign);
bool AddPoiForm(QWidget* parent, Campaign& campaign);
bool AddNpcForm(QWidget* parent, Campaign& campaign);
bool AddEnemyForm(QWidget* parent, Campaign& campaign);
bool AddItemForm(QWidget* parent, Campaign& campaign);
bool AddQuestForm(QWidget* parent, Campaign& campaign);

#endif // BUILDERFORMS_H
