#include "api.hpp"

#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>

#include "../data/prefs.hpp"

using namespace geode::prelude;

namespace gatekeeper {

static async::TaskHolder<web::WebResponse> request;

static api::Answer parse(std::string const& body) {
    auto text = string::toLower(string::trim(body));
    if (text == "true") { return api::Answer::Yes; }
    if (text == "false") { return api::Answer::No; }
    return api::Answer::Unknown;
}

bool api::enabled() {
    auto url = prefs::apiUrl();
    return url && !url->empty();
}

void api::ask(Question question, Function<void(Answer)> done) {
    auto body = matjson::makeObject({
        { "accountID", question.accountID },
        { "requestID", question.requestID },
        { "username", question.username },
        { "message", question.message },
    });

    auto req = web::WebRequest();
    req.timeout(asp::Duration::fromSecs(10)).bodyJSON(body);

    auto header = prefs::apiHeader().value_or("");
    if (auto colon = header.find(':'); colon != std::string::npos) {
        req.header(string::trim(header.substr(0, colon)), string::trim(header.substr(colon + 1)));
    }

    request.spawn(req.post(prefs::apiUrl().value_or("")), [done = std::move(done)](web::WebResponse res) mutable {
        if (!res.ok()) {
            log::warn("the approval api answered {}, leaving the request alone", res.code());
            done(Answer::Unknown);
            return;
        }

        done(parse(res.string().unwrapOrDefault()));
    });
}

void api::reset() {
    request.cancel();
}

}
