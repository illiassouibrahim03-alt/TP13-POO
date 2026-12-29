#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class AccuseReception {
public:
    virtual ~AccuseReception() = default;
    [[nodiscard]] virtual bool accuseReception() const = 0;
protected:
    AccuseReception() = default;
    AccuseReception(const AccuseReception&) = default;
    AccuseReception& operator=(const AccuseReception&) = default;
    AccuseReception(AccuseReception&&) = default;
    AccuseReception& operator=(AccuseReception&&) = default;
};

class Notificateur {
public:
    virtual ~Notificateur() = default;

    // NVI : méthode publique NON virtuelle
    void envoyer(std::string_view destinataire, std::string_view message) {
        if (message.empty()) {
            throw std::invalid_argument("message vide");
        }
        if (!destinataireValide(destinataire)) {
            throw std::invalid_argument("destinataire invalide pour ce canal");
        }
        transmettre(destinataire, message);
        ++nbEnvois_;
    }

    [[nodiscard]] int nbEnvois() const { return nbEnvois_; }
    [[nodiscard]] virtual std::string_view canal() const = 0;

protected:
    Notificateur() = default;
    Notificateur(const Notificateur&) = default;
    Notificateur& operator=(const Notificateur&) = default;
    Notificateur(Notificateur&&) = default;
    Notificateur& operator=(Notificateur&&) = default;

private:
    [[nodiscard]] virtual bool destinataireValide(std::string_view d) const = 0;
    virtual void transmettre(std::string_view d, std::string_view m) = 0;
    int nbEnvois_ = 0;
};

class NotificateurSms final : public Notificateur, public AccuseReception {
public:
    [[nodiscard]] std::string_view canal() const override { return "SMS"; }
    [[nodiscard]] bool accuseReception() const override { return true; }
private:
    [[nodiscard]] bool destinataireValide(std::string_view d) const override {
        if (d.size() != 12 || d.substr(0, 4) != "+227") return false;
        for (std::size_t i = 4; i < d.size(); ++i) {
            if (d[i] < '0' || d[i] > '9') return false;
        }
        return true;
    }
    void transmettre(std::string_view d, std::string_view m) override {
        std::string texte{m.substr(0, 160)};
        std::cout << "[SMS -> " << d << "] " << texte << "\n";
    }
};

class NotificateurCourrier final : public Notificateur {
public:
    [[nodiscard]] std::string_view canal() const override { return "Courrier"; }
private:
    [[nodiscard]] bool destinataireValide(std::string_view d) const override {
        return d.find('@') != std::string_view::npos;
    }
    void transmettre(std::string_view d, std::string_view m) override {
        std::cout << "[Courrier -> " << d << "] " << m << "\n";
    }
};

int main() {
    std::vector<std::unique_ptr<Notificateur>> notificateurs;
    notificateurs.push_back(std::make_unique<NotificateurSms>());
    notificateurs.push_back(std::make_unique<NotificateurCourrier>());

    const std::vector<std::pair<std::string, std::string>> envois{
        {"+22790123456", "Resultats publies : INF201 valide."},
        {"aicha@univ.ne", "Resultats publies : INF201 valide."},
        {"123", "Resultats publies."},
        {"+22790123456", ""}
    };

    for (auto& n : notificateurs) {
        for (const auto& [dest, msg] : envois) {
            try {
                n->envoyer(dest, msg);
            } catch (const std::invalid_argument& e) {
                std::cout << n->canal() << " refuse : " << e.what() << "\n";
            }
        }
        std::cout << n->canal() << " : " << n->nbEnvois() << " envoi(s)\n";

        if (auto* ar = dynamic_cast<AccuseReception*>(n.get())) {
            std::cout << "  accuse de reception : "
                      << (ar->accuseReception() ? "oui" : "non") << "\n";
        }
    }
}