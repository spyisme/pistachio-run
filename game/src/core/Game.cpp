#include "pistachio/Game.hpp"
#include "states/StateStack.hpp"
#include "systems/InputManager.hpp"
#include "systems/ResourceManager.hpp"
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTimer>
#include <stdexcept>

namespace pistachio {
namespace {
std::filesystem::path levelDirectory(const std::filesystem::path& dataRoot) {
    const auto cwd = std::filesystem::current_path();
    for (const auto& root : {dataRoot, dataRoot / "assets", cwd, cwd / "assets"}) {
        const auto levels = root / "levels";
        if (std::filesystem::is_regular_file(levels / "1.level")) return levels;
    }
    throw std::runtime_error("Level files are missing. Keep the levels folder beside the executable.");
}

std::filesystem::path assetDirectory(const std::filesystem::path& levels) {
    const auto root = levels.parent_path();
    std::error_code error;
    if (std::filesystem::is_directory(root / "assets", error)) return root / "assets";
    if (std::filesystem::is_directory(root / "processed", error) ||
        std::filesystem::is_directory(root / "panoramas", error) ||
        std::filesystem::is_directory(root / "sprites", error) ||
        std::filesystem::is_directory(root / "fonts", error) ||
        std::filesystem::is_directory(root / "audio", error)) return root;
    return std::filesystem::current_path() / "assets";
}
}

struct Game::Impl {
    explicit Impl(const std::filesystem::path& dataRoot) : states(levelDirectory(dataRoot)) {
        resources.load(assetDirectory(states.levels()));
    }

    StateStack states;
    ResourceManager resources;
    InputManager input;
    QElapsedTimer clock;
    QTimer timer;
    float elapsed{};
};

Game::Game(std::filesystem::path dataRoot, QWidget* parent)
    : QWidget(parent), impl_(std::make_unique<Impl>(dataRoot)) {
    setWindowTitle(QStringLiteral("Escape from Pistachio"));
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    impl_->timer.setTimerType(Qt::PreciseTimer);
    impl_->timer.setInterval(8);
    connect(&impl_->timer, &QTimer::timeout, this, &Game::tick);
}

Game::~Game() = default;

QSize Game::sizeHint() const {
    return {static_cast<int>(viewWidth), static_cast<int>(viewHeight)};
}

bool Game::event(QEvent* event) {
    switch (event->type()) {
        case QEvent::ShortcutOverride:
        case QEvent::KeyPress:
        case QEvent::KeyRelease:
            if (InputManager::usesKey(static_cast<QKeyEvent*>(event)->key())) {
                if (event->type() != QEvent::ShortcutOverride) dispatch(*event);
                event->accept();
                return true;
            }
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::MouseButtonRelease: {
            const auto& mouse = *static_cast<QMouseEvent*>(event);
            if (mouse.button() == Qt::LeftButton) {
                dispatch(mouse, mouse.position());
                event->accept();
                return true;
            }
            break;
        }
        case QEvent::FocusOut:
            dispatch(*event);
            break;
        default:
            break;
    }
    return QWidget::event(event);
}

void Game::dispatch(const QEvent& event, QPointF cursor) {
    if (impl_->states.closed()) return;
    if (const auto action = impl_->input.handle(event, RenderSurface::logical(size(), cursor))) {
        try {
            if (impl_->states.handle(*action)) impl_->input.clearTransient();
        } catch (const std::exception& error) {
            qWarning("Escape from Pistachio: %s", error.what());
            close();
            return;
        }
        if (impl_->states.closed()) close();
        else update();
    }
}

void Game::tick() {
    constexpr float fixedStep = 1.f / 120;
    const auto seconds = static_cast<float>(impl_->clock.nsecsElapsed()) / 1'000'000'000.f;
    impl_->clock.restart();
    impl_->elapsed += std::min(seconds, .10f);
    if (impl_->elapsed < fixedStep) return;
    while (impl_->elapsed >= fixedStep) {
        try {
            if (impl_->states.update(fixedStep, impl_->input.sample())) impl_->input.clearTransient();
        } catch (const std::exception& error) {
            qWarning("Escape from Pistachio: %s", error.what());
            close();
            return;
        }
        for (const auto cue : impl_->states.takeSounds()) impl_->resources.play(cue);
        if (impl_->states.closed()) {
            close();
            return;
        }
        impl_->elapsed -= fixedStep;
    }
    update();
}

void Game::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(18, 16, 31));
    RenderSurface surface(painter, size(), impl_->resources);
    impl_->states.render(surface);
}

void Game::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (impl_->states.closed()) {
        QTimer::singleShot(0, this, &QWidget::close);
        return;
    }
    impl_->elapsed = 0;
    impl_->clock.start();
    impl_->timer.start();
}

void Game::hideEvent(QHideEvent* event) {
    impl_->timer.stop();
    QWidget::hideEvent(event);
}
}
