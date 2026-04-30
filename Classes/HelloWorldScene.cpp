#include "HelloWorldScene.h"
#include "json/rapidjson.h"
#include "json/document.h"
#include "ui/CocosGUI.h"

USING_NS_CC;
using namespace rapidjson;
using namespace cocos2d::ui;

const float kCardW = 90.0f;
const float kCardH = 130.0f;
const float kAnimDur = 0.2f;

struct CardData {
    int suit;
    int face;
    float origX;
    float origY;
    bool isCovered;
    Node* sprite;
};

struct UndoStep {
    CardData* card;
    CardData* oldTopCard;
    float oldX;
    float oldY;
    bool fromStack;
};

class GameScene : public Scene {
private:
    std::vector<CardData*> _fieldCards;
    std::vector<CardData*> _stackCards;
    CardData* _topCard;
    std::vector<UndoStep> _undoList;
    Node* _cardContainer;
    Label* _infoLabel;

public:
    static Scene* createScene() {
        auto scene = new GameScene();
        if (scene && scene->init()) {
            scene->autorelease();
            return scene;
        }
        delete scene;
        return nullptr;
    }

    bool init() override {
        if (!Scene::init()) return false;

        _topCard = nullptr;
        _cardContainer = Node::create();
        addChild(_cardContainer);

        auto bg = LayerColor::create(Color4B(20, 60, 30, 255));
        addChild(bg);

        auto title = Label::createWithSystemFont("纸牌配对游戏", "Arial", 40);
        title->setPosition(Vec2(540, 1950));
        addChild(title);

        _infoLabel = Label::createWithSystemFont("点击数字相差1的牌", "Arial", 28);
        _infoLabel->setPosition(Vec2(540, 1850));
        addChild(_infoLabel);

        auto drawArea = DrawNode::create();
        drawArea->drawSolidRect(Vec2(490, 100), Vec2(590, 200), Color4F(0.3f, 0.4f, 0.3f, 0.8f));
        addChild(drawArea);

        auto drawLabel = Label::createWithSystemFont("抽牌", "Arial", 28);
        drawLabel->setPosition(Vec2(540, 150));
        addChild(drawLabel);

        auto undoBtn = Button::create();
        undoBtn->setTitleText("回退");
        undoBtn->setTitleFontSize(30);
        undoBtn->setPosition(Vec2(900, 80));
        undoBtn->addClickEventListener([this](Ref*) { onUndo(); });
        addChild(undoBtn);

        auto topArea = DrawNode::create();
        topArea->drawSolidRect(Vec2(490, 290), Vec2(590, 420), Color4F(0.5f, 0.5f, 0.6f, 0.5f));
        addChild(topArea);

        loadConfig();

        if (!_stackCards.empty()) {
            _topCard = _stackCards.back();
            _stackCards.pop_back();
            _topCard->sprite->setVisible(true);
            _topCard->sprite->setPosition(Vec2(540, 360));
            _topCard->isCovered = false;
            updateCardSprite(_topCard);
        }

        auto listener = EventListenerTouchOneByOne::create();
        listener->setSwallowTouches(true);
        listener->onTouchBegan = [this](Touch* touch, Event*) -> bool {
            Vec2 pos = touch->getLocation();

            if (pos.x > 490 && pos.x < 590 && pos.y > 100 && pos.y < 200) {
                drawCard();
                return true;
            }

            for (auto card : _fieldCards) {
                if (card->isCovered) continue;
                Rect rect = card->sprite->getBoundingBox();
                if (rect.containsPoint(pos) && _topCard) {
                    if (abs(_topCard->face - card->face) == 1) {
                        matchCard(card);
                        return true;
                    }
                }
            }
            return true;
            };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

        updateInfo();

        return true;
    }

    void loadConfig() {
        std::string path = FileUtils::getInstance()->fullPathForFilename("level.json");
        std::string content = FileUtils::getInstance()->getStringFromFile(path);

        if (content.empty()) {
            CCLOG("无法加载 level.json");
            return;
        }

        Document doc;
        doc.Parse(content.c_str());

        if (doc.HasParseError()) {
            CCLOG("JSON 解析错误");
            return;
        }

        if (doc.HasMember("Playfield")) {
            auto& arr = doc["Playfield"];
            for (unsigned int i = 0; i < arr.Size(); i++) {
                CardData* card = new CardData();
                card->suit = arr[i]["CardSuit"].GetInt();
                card->face = arr[i]["CardFace"].GetInt();
                card->origX = arr[i]["Position"]["x"].GetFloat();
                card->origY = arr[i]["Position"]["y"].GetFloat();
                card->isCovered = true;
                card->sprite = createCardSprite(card->suit, card->face);
                card->sprite->setPosition(Vec2(card->origX, card->origY));
                card->sprite->setVisible(true);
                _cardContainer->addChild(card->sprite);
                _fieldCards.push_back(card);
            }
        }

        if (doc.HasMember("Stack")) {
            auto& arr = doc["Stack"];
            for (unsigned int i = 0; i < arr.Size(); i++) {
                CardData* card = new CardData();
                card->suit = arr[i]["CardSuit"].GetInt();
                card->face = arr[i]["CardFace"].GetInt();
                card->origX = 540;
                card->origY = 200;
                card->isCovered = true;
                card->sprite = createCardSprite(card->suit, card->face);
                card->sprite->setPosition(Vec2(540, 200));
                card->sprite->setVisible(false);
                _cardContainer->addChild(card->sprite);
                _stackCards.push_back(card);
            }
        }

        updateCoverState();
    }

    Node* createCardSprite(int suit, int face) {
        Node* card = Node::create();

        auto bg = DrawNode::create();
        bg->drawSolidRect(Vec2(-kCardW / 2, -kCardH / 2), Vec2(kCardW / 2, kCardH / 2), Color4F::WHITE);
        bg->drawRect(Vec2(-kCardW / 2, -kCardH / 2), Vec2(kCardW / 2, kCardH / 2), Color4F::BLACK);
        card->addChild(bg);

        std::string faceStr = getFaceStr(face);
        std::string suitStr = getSuitStr(suit);

        auto bigLabel = Label::createWithSystemFont(faceStr, "Arial", 40);
        bigLabel->setColor((suit == 0 || suit == 3) ? Color3B::BLACK : Color3B::RED);
        bigLabel->setPosition(Vec2(0, 0));
        card->addChild(bigLabel);

        auto suitLabel = Label::createWithSystemFont(suitStr, "Arial", 30);
        suitLabel->setColor((suit == 0 || suit == 3) ? Color3B::BLACK : Color3B::RED);
        suitLabel->setPosition(Vec2(kCardW / 2 - 20, kCardH / 2 - 20));
        card->addChild(suitLabel);

        auto smallLabel = Label::createWithSystemFont(faceStr, "Arial", 20);
        smallLabel->setColor((suit == 0 || suit == 3) ? Color3B::BLACK : Color3B::RED);
        smallLabel->setPosition(Vec2(-kCardW / 2 + 15, kCardH / 2 - 15));
        card->addChild(smallLabel);

        auto cover = DrawNode::create();
        cover->drawSolidRect(Vec2(-kCardW / 2, -kCardH / 2), Vec2(kCardW / 2, kCardH / 2), Color4F(0.2f, 0.3f, 0.5f, 1.0f));
        cover->drawRect(Vec2(-kCardW / 2, -kCardH / 2), Vec2(kCardW / 2, kCardH / 2), Color4F::WHITE);
        auto backLabel = Label::createWithSystemFont("?", "Arial", 60);
        backLabel->setPosition(Vec2(0, 0));
        backLabel->setColor(Color3B::WHITE);
        cover->addChild(backLabel);
        cover->setName("cover");
        card->addChild(cover);

        return card;
    }

    void updateCardSprite(CardData* card) {
        Node* cover = card->sprite->getChildByName("cover");
        if (cover) cover->setVisible(card->isCovered);
    }

    std::string getFaceStr(int face) {
        if (face == 0) return "A";
        if (face == 9) return "10";
        if (face == 10) return "J";
        if (face == 11) return "Q";
        if (face == 12) return "K";
        return std::to_string(face + 1);
    }

    std::string getSuitStr(int suit) {
        switch (suit) {
        case 0: return "♣";
        case 1: return "♦";
        case 2: return "♥";
        case 3: return "♠";
        default: return "?";
        }
    }

    void matchCard(CardData* card) {
        UndoStep step;
        step.card = card;
        step.oldTopCard = _topCard;
        step.oldX = card->origX;
        step.oldY = card->origY;
        step.fromStack = false;
        _undoList.push_back(step);

        card->sprite->runAction(Sequence::create(
            MoveTo::create(kAnimDur, Vec2(540, 360)),
            CallFunc::create([this, card]() {
                if (_topCard) {
                    _topCard->sprite->removeFromParent();
                    delete _topCard;
                }
                _topCard = card;
                _topCard->origX = 540;
                _topCard->origY = 360;
                _topCard->isCovered = false;
                updateCardSprite(_topCard);

                auto it = std::find(_fieldCards.begin(), _fieldCards.end(), card);
                if (it != _fieldCards.end()) {
                    _fieldCards.erase(it);
                }

                updateCoverState();
                updateInfo();
                }),
            nullptr
        ));
    }

    void drawCard() {
        if (_stackCards.empty()) return;

        CardData* newCard = _stackCards.back();
        _stackCards.pop_back();

        UndoStep step;
        step.card = nullptr;
        step.oldTopCard = _topCard;
        step.oldX = 0;
        step.oldY = 0;
        step.fromStack = true;
        _undoList.push_back(step);

        newCard->sprite->setVisible(true);
        newCard->sprite->setPosition(Vec2(540, 200));
        newCard->sprite->runAction(Sequence::create(
            MoveTo::create(kAnimDur, Vec2(540, 360)),
            CallFunc::create([this, newCard]() {
                if (_topCard) {
                    _topCard->sprite->removeFromParent();
                    delete _topCard;
                }
                _topCard = newCard;
                _topCard->origX = 540;
                _topCard->origY = 360;
                _topCard->isCovered = false;
                updateCardSprite(_topCard);
                updateInfo();
                }),
            nullptr
        ));
    }

    void onUndo() {
        if (_undoList.empty()) return;

        UndoStep step = _undoList.back();
        _undoList.pop_back();

        if (step.fromStack) {
            if (step.oldTopCard) {
                if (_topCard) {
                    _topCard->sprite->removeFromParent();
                    delete _topCard;
                }
                _topCard = step.oldTopCard;
                _topCard->sprite->setPosition(Vec2(540, 360));
                _topCard->isCovered = false;
                updateCardSprite(_topCard);
            }
            if (step.card) {
                step.card->sprite->setVisible(false);
                _stackCards.push_back(step.card);
            }
        }
        else {
            if (step.card) {
                step.card->sprite->setPosition(Vec2(step.oldX, step.oldY));
                step.card->isCovered = true;
                updateCardSprite(step.card);
                _fieldCards.push_back(step.card);
            }
            if (step.oldTopCard) {
                if (_topCard) {
                    _topCard->sprite->removeFromParent();
                    delete _topCard;
                }
                _topCard = step.oldTopCard;
                _topCard->sprite->setPosition(Vec2(540, 360));
                _topCard->isCovered = false;
                updateCardSprite(_topCard);
            }
        }

        updateCoverState();
        updateInfo();
    }

    void updateCoverState() {
        std::sort(_fieldCards.begin(), _fieldCards.end(),
            [](CardData* a, CardData* b) { return a->origY < b->origY; });

        for (auto card : _fieldCards) {
            card->isCovered = false;
        }

        for (size_t i = 0; i < _fieldCards.size(); i++) {
            for (size_t j = i + 1; j < _fieldCards.size(); j++) {
                float dx = abs(_fieldCards[i]->origX - _fieldCards[j]->origX);
                float dy = abs(_fieldCards[i]->origY - _fieldCards[j]->origY);
                if (dx < kCardW && dy < kCardH) {
                    _fieldCards[i]->isCovered = true;
                    break;
                }
            }
        }

        for (auto card : _fieldCards) {
            updateCardSprite(card);
        }
    }

    void updateInfo() {
        char buf[100];
        sprintf(buf, "顶部牌: %s | 场上: %d 张 | 备用: %d 张",
            getFaceStr(_topCard ? _topCard->face : 0).c_str(),
            (int)_fieldCards.size(), (int)_stackCards.size());
        _infoLabel->setString(buf);

        if (_fieldCards.empty() && _stackCards.empty()) {
            auto winLabel = Label::createWithSystemFont("恭喜通关！", "Arial", 50);
            winLabel->setPosition(Vec2(540, 1000));
            addChild(winLabel);
        }
    }

    ~GameScene() {
        for (auto card : _fieldCards) delete card;
        for (auto card : _stackCards) delete card;
        if (_topCard) delete _topCard;
    }
};

Scene* HelloWorld::createScene() {
    return GameScene::createScene();
}