#pragma once

namespace tron
{

// Populates the Config singleton with the same key/value pairs as
// mininet-v2/data/Net_Configurations.txt, without touching the filesystem.
// Call once at startup before constructing any FrameConf/SuperFrameConf/WaveformConf/
// Dama objects (they all read Config::GetInstance().GetValue(...) from their
// constructors).
void LoadStaticConfig();

}
