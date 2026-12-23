#define NOMINMAX
#include "Dice.hpp"
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <gdiplus.h>
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>

using namespace std;
using B = unsigned char;
const int W = 1280, H = 720, N = W * H;
#define OK(call)                                                                                                       \
    {                                                                                                                  \
        HRESULT hr = (call);                                                                                           \
        if (FAILED(hr))                                                                                                \
        {                                                                                                              \
            cerr << __LINE__ << " " << hex << hr << endl;                                                              \
            exit(1);                                                                                                   \
        }                                                                                                              \
    }
HDC dc;
B *p;
CLSID png;

void label(int x, int y, int size, string s)
{
    auto f = CreateFontA(-size, 0, 0, 0, 600, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
    auto old = SelectObject(dc, f);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(239, 240, 235));
    TextOutA(dc, x, y, s.data(), s.size());
    GdiFlush();
    SelectObject(dc, old);
    DeleteObject(f);
}
void save(wstring name)
{
    Gdiplus::Bitmap b(W, H, 4 * W, PixelFormat32bppRGB, p);
    if (b.Save((name + L".png").c_str(), &png, nullptr))
        exit(4);
}

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
void video()
{
    IMFSinkWriter *writer;
    OK(MFCreateSinkWriterFromURL(L"media/demonstration.mp4", nullptr, nullptr, &writer));
    DWORD stream;
    for (int k = 0; k < 2; k++)
    {
        IMFMediaType *t;
        OK(MFCreateMediaType(&t));
        t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
        t->SetGUID(MF_MT_SUBTYPE, k ? MFVideoFormat_NV12 : MFVideoFormat_H264);
        MFSetAttributeSize(t, MF_MT_FRAME_SIZE, W, H);
        MFSetAttributeRatio(t, MF_MT_FRAME_RATE, 30, 1);
        MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        if (k)
        {
            OK(writer->SetInputMediaType(stream, t, nullptr));
        }
        else
        {
            t->SetUINT32(MF_MT_AVG_BITRATE, 1900000);
            OK(writer->AddStream(t, &stream));
        }
        t->Release();
    }
    OK(writer->BeginWriting());
    vector<B> yuv(N * 3 / 2);
    Dice dice;
    Shader shader("shaders/dice.vert", "shaders/dice.frag");
    DiceController c;
    vector<B> bufRGB(N * 4);
    for (int i = 0; i < 600; i++)
    {
        // Advance to the sample time before applying instantaneous actions.
        Arrows keys;
        keys.up = i > 300 && i <= 330;
        keys.right = i > 330 && i <= 390;
        if (i)
            c.update(1. / 30, keys);
        if (i == 240 || i == 540)
            c.toggle();
        if (i == 510)
            c.reset();
        if (i >= 390 && i < 435)
            c.zoom(6. / 45);
        if (i >= 435 && i < 510)
            c.zoom(-15. / 75);
        string caption = i < 240   ? "Automatic rotation"
                         : i < 300 ? "Space   /   Pause"
                         : i < 390 ? "Arrow keys   /   Manual rotation"
                         : i < 510 ? "Mouse wheel   /   Zoom"
                         : i < 540 ? "R   /   Reset"
                                   : "Space   /   Resume";
        renderDice(dice, shader, presentation(W, H, c), W, H);
        glReadPixels(0, 0, W, H, GL_BGRA, GL_UNSIGNED_BYTE, bufRGB.data());
        if (glGetError())
            exit(7);
        for (int y = 0; y < H; y++)
            memcpy(p + 4 * y * W, bufRGB.data() + 4 * (H - 1 - y) * W, 4 * W);
        label(42, 650, 28, caption);
        // Limited-range BT.601 luma and interleaved chroma for NV12.
        {
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++)
                {
                    int j = y * W + x;
                    auto q = p + 4 * j;
                    int r = q[2], g = q[1], b = q[0];
                    yuv[j] = 16 + ((66 * r + 129 * g + 25 * b + 128) >> 8);
                    if (!(x % 2 || y % 2))
                    {
                        int u = N + y / 2 * W + x;
                        for (int d : {4, 4 * W, 4 * W + 4})
                        {
                            r += q[d + 2];
                            g += q[d + 1];
                            b += q[d];
                        }
                        yuv[u] = 128 + ((-38 * r - 74 * g + 112 * b + 512) >> 10);
                        yuv[u + 1] = 128 + ((112 * r - 94 * g - 18 * b + 512) >> 10);
                    }
                }
        }
        IMFMediaBuffer *buf;
        IMFSample *sample;
        OK(MFCreateMemoryBuffer(yuv.size(), &buf));
        B *dst;
        OK(buf->Lock(&dst, nullptr, nullptr));
        memcpy(dst, yuv.data(), yuv.size());
        buf->Unlock();
        buf->SetCurrentLength(yuv.size());
        MFCreateSample(&sample);
        sample->AddBuffer(buf);
        sample->SetSampleTime(10000000LL * i / 30);
        sample->SetSampleDuration(10000000LL * (i + 1) / 30 - 10000000LL * i / 30);
        OK(writer->WriteSample(stream, sample));
        sample->Release();
        buf->Release();
    }
    OK(writer->Finalize());
    writer->Release();
}
void inspect()
{
    IMFAttributes *a;
    MFCreateAttributes(&a, 2);
    a->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);
    IMFSourceReader *r;
    OK(MFCreateSourceReaderFromURL(L"media/demonstration.mp4", a, &r));
    DWORD id = MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    IMFMediaType *t;
    OK(r->GetCurrentMediaType(id, &t));
    UINT32 w, h, n, d;
    GUID codec;
    MFGetAttributeSize(t, MF_MT_FRAME_SIZE, &w, &h);
    MFGetAttributeRatio(t, MF_MT_FRAME_RATE, &n, &d);
    t->GetGUID(MF_MT_SUBTYPE, &codec);
    cout << w << "x" << h << " " << n << "/" << d << " fps H264=" << (codec == MFVideoFormat_H264) << endl;
    if (w != W || h != H || n != 30 * d || codec != MFVideoFormat_H264)
        exit(6);
    t->Release();
    MFCreateMediaType(&t);
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    OK(r->SetCurrentMediaType(id, nullptr, t));
    a->Release();
    t->Release();
    DWORD flags;
    LONGLONG time;
    IMFSample *s;
    int frames = 0;
    double end = 0;
    while (true)
    {
        OK(r->ReadSample(id, 0, nullptr, &flags, &time, &s));
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
            break;
        if (!s)
            continue;
        LONGLONG dur;
        s->GetSampleDuration(&dur);
        end = (time + dur) / 1e7;
        IMFMediaBuffer *b;
        s->ConvertToContiguousBuffer(&b);
        B *q;
        DWORD len;
        b->Lock(&q, nullptr, &len);
        if (len != N * 4)
            exit(8);
        int bright = 0;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
            {
                if (q[4 * (y * W + x) + 2] > 80 && x > 380)
                {
                    if (y < 10 || y >= H - 10 || x >= W - 10)
                        exit(9);
                    bright++;
                }
            }
        if (bright < 3000 || abs(time - 10000000LL * frames / 30) > 1000)
            exit(10);
        for (int k : {0, 60, 150, 239, 270, 330, 375, 435, 509, 525, 555, 599})
            if (frames == k)
            {
                memcpy(p, q, N * 4);
                save(L"build/decoded-" + to_wstring(k));
            }
        b->Unlock();
        b->Release();
        s->Release();
        frames++;
    }
    cout << frames << " decoded, duration " << end << endl;
    r->Release();
    if (frames != 600 || abs(end - 20) > 0.001)
        exit(11);
}
int main(int argc, char **argv)
{
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    MFStartup(MF_VERSION);
    Gdiplus::GdiplusStartupInput g;
    ULONG_PTR token;
    Gdiplus::GdiplusStartup(&token, &g, nullptr);
    CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}", &png);
    dc = CreateCompatibleDC(nullptr);
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
    auto original = SelectObject(dc, CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&p, nullptr, 0));
    if (argc > 1)
    {
        inspect();
    }
    else
    {
        if (!glfwInit())
            return 2;
        glfwWindowHint(GLFW_VISIBLE, 0);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        auto w = glfwCreateWindow(W, H, "Release readback", nullptr, nullptr);
        if (!w)
            return 3;
        glfwMakeContextCurrent(w);
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
            return 4;
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glClearColor(.18f, .28f, .28f, 1);
        video();
        glfwDestroyWindow(w);
        glfwTerminate();
    }
    DeleteObject(SelectObject(dc, original));
    DeleteDC(dc);
    Gdiplus::GdiplusShutdown(token);
    MFShutdown();
    CoUninitialize();
}
