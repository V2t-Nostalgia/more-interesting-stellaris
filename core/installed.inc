#include "life/bind.h"
#include "files/bind.h"
#include "refs/bind.h"
#include "script/bind.h"
#include "media/bind.h"
namespace mis::services {
static Groups selected(){
    Groups g{};
    g.life=&mis::life::bind;
    g.files=&mis::files::bind;
    g.refs=&mis::refs::bind;
    g.script=&mis::script::bind;
    g.media=&mis::media::bind;
    return g;
}
}
