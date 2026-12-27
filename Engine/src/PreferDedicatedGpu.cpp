// Laptops often have two GPUs. The NVIDIA and AMD drivers look for these exported
// variables in the .exe and pick the dedicated GPU for OpenGL when they are set.
// (DirectX lets us choose the adapter in code instead, see DirectX11Renderer.)

#ifdef _WIN32
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif
