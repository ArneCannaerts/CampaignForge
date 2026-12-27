#include "ui/campaignbuilderpage.h"

#include <QComboBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

#include "campaign/campaign.h"
#include "campaign/quest.h"
#include "persistence/cforgestorage.h"
#include "ui/builderforms.h"
#include "ui/listtab.h"
#include "ui/uihelpers.h"
#include "world/biome.h"
#include "world/poi.h"

CampaignBuilderPage::CampaignBuilderPage(const QString& templatesFolder, QWidget* parent)
    : QWidget(parent), templatesFolder(templatesFolder)
{
    title = MakeTitle("");

    tabs = new QTabWidget;
    tabs->addTab(BuildGeneralTab(), "General");
    tabs->addTab(BuildPlayersTab(), "Players");
    AddListTabs();

    QPushButton* back = new QPushButton("Back to menu");
    saveButton = new QPushButton;
    connect(back, &QPushButton::clicked, this, &CampaignBuilderPage::Back);
    connect(saveButton, &QPushButton::clicked, this, &CampaignBuilderPage::Save);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(saveButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(tabs);
    layout->addLayout(buttons);
}

CampaignBuilderPage::~CampaignBuilderPage() = default;

// ---- Building the tabs ----

QWidget* CampaignBuilderPage::BuildGeneralTab()
{
    nameField = new QLineEdit;
    nameField->setMaxLength(100);   // the name is also used as the file name
    descriptionField = new QPlainTextEdit;

    connect(nameField, &QLineEdit::textChanged, this, [this]() { changed = true; });
    connect(descriptionField, &QPlainTextEdit::textChanged, this, [this]() { changed = true; });

    QWidget* tab = new QWidget;
    QFormLayout* form = new QFormLayout(tab);
    form->addRow("Name", nameField);
    form->addRow("Description", descriptionField);
    return tab;
}

QWidget* CampaignBuilderPage::BuildPlayersTab()
{
    minPlayersField = new QSpinBox;
    minPlayersField->setRange(1, 99);
    maxPlayersField = new QSpinBox;
    maxPlayersField->setRange(1, 99);
    statMethodField = MakeEnumBox(StatMethod::MANUAL);
    startingItems = new QListWidget;

    connect(minPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(maxPlayersField, &QSpinBox::valueChanged, this, [this]() { changed = true; });
    connect(statMethodField, &QComboBox::currentIndexChanged, this, [this]() { changed = true; });

    // Ticking an item goes straight to the campaign, so it knows the item is in use
    connect(startingItems, &QListWidget::itemChanged, this, [this](QListWidgetItem* row)
    {
        const ItemID id = campaign->GetItems()[startingItems->row(row)]->GetID();
        if (row->checkState() == Qt::Checked)
            campaign->AddStartingItem(id);
        else
            campaign->RemoveStartingItem(id);
        changed = true;
    });

    QWidget* tab = new QWidget;
    QFormLayout* form = new QFormLayout(tab);
    form->addRow("Minimum players", minPlayersField);
    form->addRow("Maximum players", maxPlayersField);
    form->addRow("How players get their stats", statMethodField);
    form->addRow("New characters start with", startingItems);
    return tab;
}

void CampaignBuilderPage::AddListTabs()
{
    // Each tab gets three functions: the text of its rows, what Add does and what Remove does
    auto addTab = [this](const QString& name, std::function<QStringList()> getRows,
                         std::function<bool()> add, std::function<void(int)> remove)
    {
        ListTab* tab = new ListTab(getRows, add, remove);
        connect(tab, &ListTab::Changed, this, [this]()
        {
            changed = true;
            ShowStartingItems();   // an item may have been added or removed
        });
        listTabs.push_back(tab);
        tabs->addTab(tab, name);
    };

    addTab("Items",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Item>& i : campaign->GetItems())
                rows.append(ToQt(i->GetName() + " (" + ToString(i->GetType()) + ")"));
            return rows;
        },
        [this]() { return AddItemForm(this, *campaign); },
        [this](int row) { campaign->RemoveItem(campaign->GetItems()[row]->GetID()); });

    addTab("Quests",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Quest>& q : campaign->GetQuests())
                rows.append(ToQt(q->GetTitle()));
            return rows;
        },
        [this]() { return AddQuestForm(this, *campaign); },
        [this](int row) { campaign->RemoveQuest(*campaign->GetQuests()[row]); });

    addTab("NPCs",
        [this]()
        {
            QStringList rows;
            for (const Character* c : GetCharacters(false))
                rows.append(ToQt(c->GetInfo().name + " (" + static_cast<const NPC*>(c)->GetRole() + ")"));
            return rows;
        },
        [this]() { return AddNpcForm(this, *campaign); },
        [this](int row) { campaign->RemoveCharacter(*GetCharacters(false)[row]); });

    addTab("Enemies",
        [this]()
        {
            QStringList rows;
            for (const Character* c : GetCharacters(true))
            {
                const Enemy* enemy = static_cast<const Enemy*>(c);
                rows.append(ToQt(c->GetInfo().name) + " (challenge " + QString::number(enemy->GetChallangeRating())
                            + ", " + QString::number(enemy->GetDrops().GetDrops().size()) + " drops)");
            }
            return rows;
        },
        [this]() { return AddEnemyForm(this, *campaign); },
        [this](int row) { campaign->RemoveCharacter(*GetCharacters(true)[row]); });

    addTab("Biomes",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<Biome>& b : campaign->GetMap().GetBiomes())
                rows.append(ToQt(b->GetName() + " (" + ToString(b->GetKind()) + ")"));
            return rows;
        },
        [this]() { return AddBiomeForm(this, *campaign); },
        [this](int row) { campaign->GetMap().RemoveBiome(*campaign->GetMap().GetBiomes()[row]); });

    addTab("Places",
        [this]()
        {
            QStringList rows;
            for (const std::unique_ptr<POI>& p : campaign->GetMap().GetPois())
                rows.append(ToQt(p->GetName() + " (" + ToString(p->GetKind()) + "): " + p->Describe()));
            return rows;
        },
        [this]() { return AddPoiForm(this, *campaign); },
        [this](int row) { campaign->GetMap().RemovePoi(*campaign->GetMap().GetPois()[row]); });
}

std::vector<Character*> CampaignBuilderPage::GetCharacters(bool enemies) const
{
    std::vector<Character*> result;
    for (const std::unique_ptr<Character>& c : campaign->GetCharacters())
    {
        if (c->EarnsXp())
            continue;   // a player character
        if (c->IsEnemy() == enemies)
            result.push_back(c.get());
    }
    return result;
}

// ---- Opening and saving ----

void CampaignBuilderPage::StartNew()
{
    campaign = std::make_unique<Campaign>();
    path.clear();
    title->setText("Create campaign");
    saveButton->setText("Create campaign");
    ShowCampaign();
}

void CampaignBuilderPage::OpenTemplate(const QString& templatePath)
{
    campaign = CForgeStorage().Load(ToPath(templatePath));
    path = templatePath;
    title->setText("Edit campaign");
    saveButton->setText("Save changes");
    ShowCampaign();
}

void CampaignBuilderPage::ShowCampaign()
{
    nameField->setText(ToQt(campaign->GetName()));
    descriptionField->setPlainText(ToQt(campaign->GetDescription()));
    minPlayersField->setValue(campaign->GetMinPlayers());
    maxPlayersField->setValue(campaign->GetMaxPlayers());
    statMethodField->setCurrentIndex(static_cast<int>(campaign->GetStatMethod()));
    ShowStartingItems();
    for (ListTab* tab : listTabs)
        tab->Refresh();

    tabs->setCurrentIndex(0);
    changed = false;   // filling in the fields is not a change by the user
}

void CampaignBuilderPage::ShowStartingItems()
{
    const std::vector<ItemID>& chosen = campaign->GetStartingItems();

    startingItems->blockSignals(true);   // filling the list isn't the same as ticking
    startingItems->clear();
    for (const std::unique_ptr<Item>& i : campaign->GetItems())
    {
        const bool isChosen = std::find(chosen.begin(), chosen.end(), i->GetID()) != chosen.end();
        QListWidgetItem* row = new QListWidgetItem(ToQt(i->GetName()), startingItems);
        row->setCheckState(isChosen ? Qt::Checked : Qt::Unchecked);
    }
    startingItems->blockSignals(false);
}

void CampaignBuilderPage::Save()
{
    const QString name = nameField->text().trimmed();
    if (name.isEmpty())
    {
        ShowError(this, "Give the campaign a name first.");
        return;
    }

    // A new campaign gets a file named after it. An edited one keeps the file it came from.
    QString file = path;
    if (file.isEmpty())
    {
        file = templatesFolder + "/" + FileNameFor(name) + ".cforge";
        if (QFile::exists(file))
        {
            ShowError(this, "There is already a campaign with this name.");
            return;
        }
    }

    try
    {
        campaign->SetName(name.toStdString());
        campaign->SetDescription(descriptionField->toPlainText().toStdString());
        campaign->SetPlayerLimits(minPlayersField->value(), maxPlayersField->value());
        campaign->SetStatMethod(PickedEnum<StatMethod>(statMethodField));
    }
    catch (const std::logic_error& error)   // the campaign refused a value
    {
        ShowError(this, ToQt(error.what()));
        return;
    }

    if (!CForgeStorage().Save(*campaign, ToPath(file)))
    {
        ShowError(this, "The campaign could not be saved to " + file);
        return;
    }

    path = file;
    changed = false;
    emit Saved();
}

void CampaignBuilderPage::Back()
{
    if (changed && !Confirm(this, "Go back without saving? Your changes are lost."))
        return;
    emit BackClicked();
}
