#ifndef CAMPAIGNLISTPAGE_H
#define CAMPAIGNLISTPAGE_H

#include <QString>
#include <QWidget>

class QVBoxLayout;

namespace cforge
{

// A screen that lists every campaign file in one folder: name, description and a button.
// Continue, Start new and Edit all use this class, each with its own folder and button text.
// Every campaign can be exported, and one can be imported from a file.
class CampaignListPage : public QWidget
{
    Q_OBJECT

public:
    CampaignListPage(const QString& title, const QString& folder, const QString& buttonText,
                     bool playthroughs = false, QWidget* parent = nullptr);   // playthroughs: the folder holds started games

    void Refresh();   // reads the folder again, call it every time the page is shown

signals:
    void CampaignChosen(const QString& path);   // the button of a campaign was clicked
    void BackClicked();

private:
    void AddRow(const QString& path);
    void Delete(const QString& path, const QString& name);
    void Export(const QString& path);
    void Import();

    QString folder;
    QString buttonText;
    bool playthroughs;
    QWidget* rows = nullptr;            // holds one row per campaign
    QVBoxLayout* rowsLayout = nullptr;
};

} // namespace cforge

#endif // CAMPAIGNLISTPAGE_H
