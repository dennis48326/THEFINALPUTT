// The green and everything on it: the drawing half of launcher.cpp, inside its namespace.

using Vec = std::array<float, 3>;

D2D1_POINT_2F PuttAt(float t) {  // the line of the putt, from the ball to the middle of the cup
  constexpr D2D1_POINT_2F a = kBallSpot, b{500, 318}, c{800, 282}, d = kCup;
  const float u = 1 - t;
  return Point2F(u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * c.x + t * t * t * d.x,
                 u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * c.y + t * t * t * d.y);
}

ComPtr<ID2D1PathGeometry> Window::Shape(const std::vector<D2D1_POINT_2F>& points, bool closed) {
  // A smooth curve through the points (Catmull-Rom as Bezier segments).
  ComPtr<ID2D1PathGeometry> shape;
  ComPtr<ID2D1GeometrySink> sink;
  d2d_->CreatePathGeometry(&shape);
  shape->Open(&sink);
  const int count = static_cast<int>(points.size());
  const auto at = [&](int i) {
    return closed ? points[(i + count) % count] : points[std::clamp(i, 0, count - 1)];
  };
  sink->BeginFigure(points[0], closed ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
  for (int i = 0; i < (closed ? count : count - 1); ++i) {
    const D2D1_POINT_2F p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
    sink->AddBezier(D2D1::BezierSegment(Point2F(p1.x + (p2.x - p0.x) / 6, p1.y + (p2.y - p0.y) / 6),
                                        Point2F(p2.x - (p3.x - p1.x) / 6, p2.y - (p3.y - p1.y) / 6), p2));
  }
  sink->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
  sink->Close();
  return shape;
}

void Window::DrawGrass(ID2D1RenderTarget* t, ID2D1Geometry* inside, int blades, float length, UINT32 dark,
                       UINT32 light, float strength) {
  std::mt19937 random(static_cast<unsigned>(blades));
  const auto any = [&](float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(random);
  };
  if (inside) {
    t->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), inside), nullptr);
  }
  for (int i = 0; i < blades; ++i) {
    const float x = any(kControls * kWidth, kWidth * 2), y = any(0, kHeight), l = any(0.5f, 1) * length;
    const float turn = any(-0.9f, 0.9f) - 0.7f;
    t->DrawLine(Point2F(x, y), Point2F(x + std::cos(turn) * l, y + std::sin(turn) * l),
                Brush(i % 2 ? dark : light, any(0.3f, 1) * strength), 1);
  }
  if (inside) {
    t->PopLayer();
  }
}

void Window::DrawWater(ID2D1RenderTarget* t) {
  const auto edge = [&](float grow) {
    return Shape({Point2F(-2800, -80), Point2F(-700 + grow, -80), Point2F(-560 + grow, 90 + grow),
                  Point2F(-690 + grow, 330), Point2F(-600 + grow, 560), Point2F(-820 + grow, 800 + grow),
                  Point2F(-2800, 820)},
                 true);
  };
  t->FillGeometry(edge(26).Get(), Brush(0x2C4F1F, 0.9f));
  t->FillGeometry(edge(9).Get(), Brush(0x6D6A47));
  const auto pond = edge(0);
  t->FillGeometry(pond.Get(), Linear(t, Point2F(-1280, 0), Point2F(-560, 720),
                                     {{0, ColorF(0x6F93A6)}, {0.45f, ColorF(0x2F5C73)}, {1, ColorF(0x173D50)}})
                                  .Get());
  t->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), pond.Get()), nullptr);
  std::mt19937 random(8);
  const auto any = [&](float low, float high) {
    return std::uniform_real_distribution<float>(low, high)(random);
  };
  for (int i = 0; i < 690; ++i) {
    const float x = any(-2600, -560), y = any(0, kHeight), l = any(8, 46);
    t->DrawLine(Point2F(x, y), Point2F(x + l, y + any(-1.5f, 1.5f)), Brush(0xD9E8EC, any(0.05f, 0.3f)), 1.2f);
  }
  t->DrawGeometry(pond.Get(), Brush(0x0C2A38, 0.55f), 16);
  t->PopLayer();
}

void Window::DrawBunker(ID2D1RenderTarget* t) {
  const auto edge = [&](float grow) {
    return Shape({Point2F(1720 - grow, 120), Point2F(1850, 20 - grow), Point2F(2130, 66 - grow),
                  Point2F(2420, 10 - grow), Point2F(2620 + grow, 210), Point2F(2520 + grow, 470),
                  Point2F(2590 + grow, 650), Point2F(2300, 742 + grow), Point2F(2060, 650 + grow),
                  Point2F(1830, 700 + grow), Point2F(1700 - grow, 520), Point2F(1776 - grow, 330)},
                 true);
  };
  t->FillGeometry(edge(20).Get(), Brush(0x24461A));
  const auto sand = edge(0);
  t->FillGeometry(sand.Get(), Linear(t, Point2F(1720, 0), Point2F(2560, 720),
                                     {{0, ColorF(0xCDB98A)}, {0.5f, ColorF(0xE6D6AC)}, {1, ColorF(0xF2E6C4)}})
                                  .Get());
  t->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), sand.Get()), nullptr);
  for (int i = 0; i < 74; ++i) {  // the rake
    const float y = -120 + static_cast<float>(i) * 13;
    std::vector<D2D1_POINT_2F> line;
    for (int k = 0; k < 9; ++k) {
      const float x = 1660 + static_cast<float>(k) * 125;
      line.push_back(Point2F(x, y + std::sin(x * 0.006f) * 34));
    }
    t->DrawGeometry(Shape(line, false).Get(), Brush(0xA58E5E, 0.32f), 2);
    t->SetTransform(Matrix3x2F::Translation(0, 2) * Now2x3(t));
    t->DrawGeometry(Shape(line, false).Get(), Brush(kPaper, 0.4f), 1.4f);
    t->SetTransform(Matrix3x2F::Translation(0, -2) * Now2x3(t));
  }
  // The lip throws its shadow onto the sand, away from the low sun
  t->SetTransform(Matrix3x2F::Translation(12, 14) * Now2x3(t));
  t->DrawGeometry(sand.Get(), Brush(0x6E5A33, 0.34f), 34);
  t->SetTransform(Matrix3x2F::Translation(-12, -14) * Now2x3(t));
  t->PopLayer();
}

void Window::DrawGreen(ID2D1RenderTarget* t) {
  // Drawn with x = 0 at the left edge of the home view.
  const D2D1_RECT_F all = RectF(kControls * kWidth, 0, kWidth * 2, kHeight);
  t->FillRectangle(all, Brush(0x3C6A2A));
  DrawGrass(t, nullptr, 34600, 11, 0x27501B, 0x6A9741, 0.55f);
  DrawWater(t);

  const auto green = Shape({Point2F(-360, -160), Point2F(420, -260), Point2F(1380, -220), Point2F(1680, 60),
                            Point2F(1600, 420), Point2F(1690, 760), Point2F(1200, 960), Point2F(200, 940),
                            Point2F(-330, 820), Point2F(-450, 420)},
                           true);
  t->DrawGeometry(green.Get(), Brush(0x4C7F33), 74);  // the fringe
  t->FillGeometry(green.Get(), Brush(0x5F9A41));
  t->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), green.Get()), nullptr);
  // The mower's stripes
  t->SetTransform(Matrix3x2F::Rotation(-24, Point2F(640, 360)) * Now2x3(t));
  for (int i = -14; i < 16; ++i) {
    const float x = 640 + static_cast<float>(i) * 118;
    t->FillRectangle(RectF(x, -1400, x + 118, 2100), Brush(i % 2 ? 0x6EAA4B : 0x568F3B, 0.8f));
  }
  t->SetTransform(Matrix3x2F::Rotation(24, Point2F(640, 360)) * Now2x3(t));
  t->PopLayer();
  DrawGrass(t, green.Get(), 80000, 5, 0x3F7430, 0x9CCB6C, 0.42f);
  DrawBunker(t);

  // The low sun from the upper left, and the shadow of the trees behind the player
  const D2D1_POINT_2F sun = Point2F(420, 60);
  t->FillRectangle(all, Radial(t, sun, 1500, 900, {{0, ColorF(0xFFE3A0, 0.34f)}, {0.6f, ColorF(0xFFE3A0, 0.06f)}, {1, ColorF(0xFFE3A0, 0)}}).Get());
  for (const auto& [x, y, rx, ry] : {std::array{80.0f, 760.0f, 520.0f, 190.0f}, std::array{620.0f, 800.0f, 480.0f, 170.0f},
                                     std::array{1180.0f, 790.0f, 560.0f, 210.0f}, std::array{1500.0f, 640.0f, 300.0f, 170.0f},
                                     std::array{-420.0f, 720.0f, 420.0f, 200.0f}}) {
    const D2D1_POINT_2F centre = Point2F(x, y);
    t->FillEllipse(Ellipse(centre, rx, ry), Radial(t, centre, rx, ry,
                                                  {{0, ColorF(0x0B2417, 0.72f)}, {0.6f, ColorF(0x0B2417, 0.5f)}, {1, ColorF(0x0B2417, 0)}})
                                                .Get());
  }

  // The flagstick, laid down beyond the hole
  const D2D1_POINT_2F foot = Point2F(812, 226), top = Point2F(1222, 122);
  const auto stick = [&](float dx, float dy, UINT32 color, float alpha, float width) {
    t->DrawLine(Point2F(foot.x + dx, foot.y + dy), Point2F(top.x + dx, top.y + dy), Brush(color, alpha), width);
  };
  stick(5, 9, 0x0B2417, 0.4f, 9);
  stick(0, 0, 0xE9E3D0, 1, 8);
  stick(0, 2.5f, 0x9D9885, 0.8f, 2.5f);
  t->DrawLine(foot, Point2F(foot.x + 26, foot.y - 6.6f), Brush(0x34383A), 9);
  const auto flag = Shape({Point2F(1062, 163), Point2F(1112, 152), Point2F(1162, 138), Point2F(1212, 126), Point2F(1232, 176),
                           Point2F(1188, 204), Point2F(1142, 200), Point2F(1086, 224)},
                          true);
  t->SetTransform(Matrix3x2F::Translation(6, 10) * Now2x3(t));
  t->FillGeometry(flag.Get(), Brush(0x0B2417, 0.38f));
  t->SetTransform(Matrix3x2F::Translation(-6, -10) * Now2x3(t));
  t->FillGeometry(flag.Get(), Linear(t, Point2F(1062, 160), Point2F(1226, 190),
                                     {{0, ColorF(0xE4512F)}, {0.35f, ColorF(0xB9331A)}, {0.6f, ColorF(0xDE4A29)}, {1, ColorF(0xA32A14)}})
                                  .Get());

  // The cup
  t->FillEllipse(Ellipse(kCup, kCupRadius + 5, kCupRadius + 5), Brush(0x2D5A22, 0.7f));
  ComPtr<ID2D1EllipseGeometry> hole;
  d2d_->CreateEllipseGeometry(Ellipse(kCup, kCupRadius, kCupRadius), &hole);
  t->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), hole.Get()), nullptr);
  t->FillGeometry(hole.Get(), Brush(0x3A2A1B));  // soil, then the white liner, lit where the sun reaches it
  const float inner = kCupRadius - 7;
  t->FillEllipse(Ellipse(kCup, inner, inner), Linear(t, Point2F(kCup.x - inner, kCup.y - inner), Point2F(kCup.x + inner, kCup.y + inner),
                                                    {{0, ColorF(0x4E5250)}, {0.55f, ColorF(0x9FA199)}, {1, ColorF(0xF4EFDF)}})
                                                 .Get());
  const D2D1_POINT_2F deep = Point2F(kCup.x - 10, kCup.y - 10);
  t->FillEllipse(Ellipse(deep, inner - 9, inner - 9), Radial(t, Point2F(deep.x + 12, deep.y + 12), inner, inner,
                                                            {{0, ColorF(0x0A0F0C)}, {0.7f, ColorF(0x0D1310)}, {1, ColorF(0x27302B)}})
                                                         .Get());
  t->PopLayer();
}

bool Window::CreateTarget() {
  target_.Reset();
  world_.Reset();
  brush_.Reset();
  RECT client;
  GetClientRect(window_, &client);
  chain_.Reset();
  ComPtr<ID3D11Device> device;
  for (const D3D_DRIVER_TYPE driver : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
    if (!device) {
      D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                        D3D11_SDK_VERSION, &device, nullptr, nullptr);
    }
  }
  ComPtr<IDXGIDevice1> dxgi;
  ComPtr<IDXGIAdapter> adapter;
  ComPtr<IDXGIFactory2> factory;
  ComPtr<ID2D1Device> drawing;
  ComPtr<IDXGISurface> surface;
  ComPtr<ID2D1Bitmap1> picture;
  DXGI_SWAP_CHAIN_DESC1 chain{};
  chain.Width = static_cast<UINT>(client.right);
  chain.Height = static_cast<UINT>(client.bottom);
  chain.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
  chain.SampleDesc.Count = 1;
  chain.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  chain.BufferCount = 2;
  chain.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
  if (!device || FAILED(device.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) ||
      FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))) ||
      FAILED(factory->CreateSwapChainForHwnd(device.Get(), window_, &chain, nullptr, nullptr, &chain_)) ||
      FAILED(d2d_->CreateDevice(dxgi.Get(), &drawing)) ||
      FAILED(drawing->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &target_)) ||
      FAILED(chain_->GetBuffer(0, IID_PPV_ARGS(&surface))) ||
      FAILED(target_->CreateBitmapFromDxgiSurface(
          surface.Get(),
          D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
                                  D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), 96, 96),
          &picture)) ||
      FAILED(target_->CreateSolidColorBrush(ColorF(0), &brush_))) {
    target_.Reset();
    return false;
  }
  factory->MakeWindowAssociation(window_, DXGI_MWA_NO_ALT_ENTER);
  target_->SetTarget(picture.Get());
  // The whole ground once, all views wide, as fine as a graphics card's pictures may be
  const float fine = std::min(scale_, 16384 / (kWidth * kPages));
  const D2D1_SIZE_F pixels = D2D1::SizeF(std::ceil(kWidth * kPages * fine), std::ceil(kHeight * fine));
  ComPtr<ID2D1BitmapRenderTarget> to;
  if (FAILED(target_->CreateCompatibleRenderTarget(pixels, &to))) {
    return false;
  }
  t_ = to.Get();
  t_->BeginDraw();
  t_->SetTransform(Matrix3x2F::Translation(-kControls * kWidth, 0) * Matrix3x2F::Scale(fine, fine));
  DrawGreen(t_);
  const HRESULT result = t_->EndDraw();
  t_ = target_.Get();
  return SUCCEEDED(result) && SUCCEEDED(to->GetBitmap(&world_));
}

void Window::DrawNav() {
  static constexpr const wchar_t* kNames[] = {L"Controls", L"Online", L"Play", L"Settings"};
  for (int page = kControls; page <= kSettings; ++page) {
    const float near = std::clamp(1.0f - std::abs(camera_ - static_cast<float>(page)), 0.0f, 1.0f);
    Text(kNames[page - kControls], TabBox(page), 21, kPaper, 1, 600, kTextFont, hover_tab_ == page ? 1.0f : 0.72f + 0.28f * near);
  }
  const D2D1_RECT_F on = TabBox(0);
  const float middle = (on.left + on.right) / 2 + camera_ * kTabStep;
  target_->FillRectangle(RectF(middle - 34, on.bottom - 5, middle + 34, on.bottom - 2), Brush(kFlag));

  const auto line = [&](float x0, float y0, float x1, float y1, float alpha) {
    target_->DrawLine(Point2F(x0, y0), Point2F(x1, y1), Brush(kPaper, alpha), 2);
  };
  const auto button = [&](const D2D1_RECT_F& box, bool hot) {
    if (hot) {
      target_->FillRoundedRectangle(RoundedRect(box, 6, 6), Brush(kPaper, 0.18f));
    }
  };
  button(kMinimizeBox, hover_minimize_);
  line(kMinimizeBox.left + 13, 44, kMinimizeBox.right - 13, 44, 0.9f);
  button(kQuitBox, hover_quit_ || quit_focus_);
  Text(L"Quit", kQuitBox, 18, kPaper, 1, 600);
  if (quit_focus_) {
    target_->DrawRoundedRectangle(RoundedRect(kQuitBox, 6, 6), Brush(kPaper), 2);
  }
  target_->FillEllipse(Ellipse(Point2F(36, 42), 5, 5), Brush(pad_ ? 0x9BE070 : 0xA9B5A6, pad_ ? 1.0f : 0.8f));
  Text(pad_ ? L"Controller connected" : L"No controller found", RectF(50, 24, 300, 60), 15, kPaper, 0, 400);
}

void Window::DrawBall(D2D1_POINT_2F at, float r, float lift, float dark, float words) {
  ID2D1RenderTarget* t = target_.Get();
  if (dark < 0.05f) {  // long evening shadow, away from the sun
    const D2D1_POINT_2F base = Point2F(at.x + r * 0.62f + lift, at.y + r * 0.66f + lift);
    t->SetTransform(Matrix3x2F::Rotation(46, base) * Matrix3x2F::Scale(scale_, scale_));
    t->FillEllipse(Ellipse(base, r * 1.62f, r * 0.98f), Radial(t, base, r * 1.62f, r * 0.98f,
                                                              {{0, ColorF(0x0B2417, 0.72f)}, {0.62f, ColorF(0x0B2417, 0.5f)}, {1, ColorF(0x0B2417, 0)}})
                                                           .Get());
    t->SetTransform(Matrix3x2F::Scale(scale_, scale_));
  }
  at.x -= lift * 0.4f;
  at.y -= lift * 0.6f;
  const D2D1_POINT_2F light = Point2F(at.x - r * 0.38f, at.y - r * 0.42f);
  t->FillEllipse(Ellipse(at, r, r), Radial(t, light, r * 1.62f, r * 1.62f,
                                           {{0, ColorF(0xFFFFFF)}, {0.42f, ColorF(0xF6F2E6)}, {0.8f, ColorF(0xC3BFAE)}, {1, ColorF(0x8D9280)}})
                                        .Get());
  // The dimples turn with the ball
  constexpr int kDimples = 210;
  for (int i = 0; i < kDimples; ++i) {
    const float h = 1 - 2 * (static_cast<float>(i) + 0.5f) / kDimples, round = std::sqrt(1 - h * h);
    const float turn = static_cast<float>(i) * 2.399963f;
    const Vec p{round * std::cos(turn), h, round * std::sin(turn)};
    Vec q{};
    for (int k = 0; k < 3; ++k) {
      q[k] = spin_[k][0] * p[0] + spin_[k][1] * p[1] + spin_[k][2] * p[2];
    }
    if (q[2] < 0.12f) {
      continue;
    }
    const D2D1_POINT_2F c = Point2F(at.x + q[0] * r * 0.97f, at.y + q[1] * r * 0.97f);
    const float size = r * 0.088f;
    const float side = std::atan2(q[1], q[0]) * 57.29578f;
    t->SetTransform(Matrix3x2F::Rotation(side, c) * Matrix3x2F::Scale(scale_, scale_));
    const float strength = 0.17f * std::min(1.0f, q[2] * 1.6f);
    t->FillEllipse(Ellipse(c, size * q[2], size), Brush(0x6B705E, strength));
    t->SetTransform(Matrix3x2F::Scale(scale_, scale_));
    t->FillEllipse(Ellipse(Point2F(c.x + size * 0.3f, c.y + size * 0.34f), size * 0.62f * q[2], size * 0.62f), Brush(0xFFFFFF, strength * 1.5f));
  }
  if (words > 0.01f) {
    Text(L"PLAY", RectF(at.x - r, at.y - 26, at.x + r, at.y + 22), 33, have_game_ ? kNight : 0x8A8F80, 1, 700, kTextFont, words);
    t->FillRectangle(RectF(at.x - 17, at.y + 22, at.x + 17, at.y + 25), Brush(have_game_ ? kFlag : 0x8A8F80, words));
  }
  if (dark > 0) {
    t->FillEllipse(Ellipse(at, r + 1, r + 1), Brush(0x0A0F0C, dark));
  }
}

void Window::RollTo(D2D1_POINT_2F at) {  // turns the ball by the way it went
  const float dx = at.x - rolled_.x, dy = at.y - rolled_.y, way = std::hypot(dx, dy);
  rolled_ = at;
  if (way < 0.01f || way > 200) {
    return;
  }
  // The axis lies in the ground, square to the way; the side toward the viewer moves along the way.
  const float x = -dy / way, y = dx / way, angle = way / kBall, c = std::cos(angle), s = std::sin(angle), u = 1 - c;
  const std::array<Vec, 3> turn{Vec{c + x * x * u, x * y * u, y * s}, Vec{x * y * u, c + y * y * u, -x * s}, Vec{-y * s, x * s, c}};
  std::array<Vec, 3> next{};
  for (int i = 0; i < 3; ++i) {
    for (int k = 0; k < 3; ++k) {
      next[i][k] = turn[i][0] * spin_[0][k] + turn[i][1] * spin_[1][k] + turn[i][2] * spin_[2][k];
    }
  }
  spin_ = next;
}

void Window::DrawPutt() {
  const double now = Now();
  const float x = -camera_ * kWidth;
  const bool idle = state_ == State::kIdle, rolling = state_ == State::kRoll && motion_;
  const float t = rolling ? std::clamp(static_cast<float>((now - state_since_) / kRollTime), 0.0f, 1.0f) : 0;
  const float gone = rolling ? 1 - std::pow(1 - t, 1.9f) : 0;  // it slows down toward the cup

  // The read: dots along the line, moving toward the cup while the ball is chosen
  if (idle || rolling) {
    const float flow = motion_ ? static_cast<float>(std::fmod(now * 0.55 * lift_, 1.0)) : 0;
    for (int i = 0; i < 19; ++i) {
      const float at = (static_cast<float>(i) + 1.5f + flow) / 22;
      if (at < gone + 0.05f) {
        continue;
      }
      const D2D1_POINT_2F p = PuttAt(at);
      if (std::hypot(p.x - kBallSpot.x, p.y - kBallSpot.y) < kBall + 12 || std::hypot(p.x - kCup.x, p.y - kCup.y) < kCupRadius + 14) {
        continue;
      }
      target_->FillEllipse(Ellipse(Point2F(p.x + x, p.y), 4, 4), Brush(kPaper, have_game_ ? 0.5f + 0.4f * lift_ : 0.25f));
    }
  }
  if (state_ == State::kRoll && !motion_) {
    return;
  }
  if (rolling) {
    D2D1_POINT_2F p = PuttAt(gone);
    RollTo(p);
    const float fall = std::clamp(static_cast<float>((now - state_since_ - kRollTime * 0.86) / (kDropTime + kRollTime * 0.14)), 0.0f, 1.0f);
    if (fall > 0) {
      ComPtr<ID2D1EllipseGeometry> hole;
      d2d_->CreateEllipseGeometry(Ellipse(Point2F(kCup.x + x, kCup.y), kCupRadius - 7, kCupRadius - 7), &hole);
      const float inside = std::clamp(1.4f - std::hypot(p.x - kCup.x, p.y - kCup.y) / kCupRadius, 0.0f, 1.0f);
      if (inside > 0.6f) {
        target_->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), hole.Get()), nullptr);
      }
      DrawBall(Point2F(p.x + x, p.y + fall * fall * 16), kBall * (1 - 0.26f * fall * fall), 0, 0.06f + 0.66f * fall * fall, 0);
      if (inside > 0.6f) {
        target_->PopLayer();
      }
    } else {
      DrawBall(Point2F(p.x + x, p.y), kBall, 0, 0, std::max(0.0f, 1 - t * 14));
    }
    return;
  }
  if (!idle) {  // it lies in the cup
    ComPtr<ID2D1EllipseGeometry> hole;
    d2d_->CreateEllipseGeometry(Ellipse(Point2F(kCup.x + x, kCup.y), kCupRadius - 7, kCupRadius - 7), &hole);
    target_->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), hole.Get()), nullptr);
    DrawBall(Point2F(kCup.x + x, kCup.y + 16), kBall * 0.74f, 0, 0.72f, 0);
    target_->PopLayer();
    return;
  }
  // Back on its spot: set down from the hand
  const float down = motion_ ? static_cast<float>(std::clamp((now - placed_) / 0.45, 0.0, 1.0)) : 1;
  DrawBall(Point2F(kBallSpot.x + x, kBallSpot.y), kBall, (1 - Ease(down)) * 60 + lift_ * 7, 0, 1);
  if (have_game_ && !quit_focus_ && (hover_ball_ || by_key_)) {
    const float o = lift_ * 7;
    target_->DrawEllipse(Ellipse(Point2F(kBallSpot.x + x - o * 0.4f, kBallSpot.y - o * 0.6f), kBall + 8, kBall + 8), Brush(kPaper, 0.95f), 3);
  }
}

void Window::DrawHome() {
  const float x = -camera_ * kWidth;
  Text(L"The Final Putt", RectF(x + 62, 92, x + 900, 192), 82, kPaper, 0, 700, kTitleFont);
  Text(L"Tiger Woods PGA TOUR 14", RectF(x + 67, 188, x + 900, 222), 20, kPaper, 0, 400, kTextFont, 0.92f);
  std::wstring first, second = L"In the game, Esc brings you back here";
  bool bad = false;
  if (!have_game_) {
    first = L"The disc image is missing.";
    second = L"Put your Tiger Woods PGA TOUR 14 .iso in the TW14 folder and start this again.";
    bad = true;
  } else if (state_ == State::kStarting || state_ == State::kRoll) {
    first = L"Starting the game";
  } else if (state_ == State::kLeaving) {
    first = L"Closing the game";
  } else if (!message_.empty()) {
    first = message_;
    bad = bad_news_;
  } else {
    first = std::wstring(rows_[kDetail].value ? L"2560 × 1440" : L"1280 × 720") + L", " + rows_[kDriver].choices[rows_[kDriver].value] +
            L", " + (rows_[kScreen].value ? L"window" : L"full screen");
    if (!player_.empty()) {
      first += L", online as " + std::wstring(player_.begin(), player_.end());
    }
  }
  if (bad) {
    target_->FillRectangle(RectF(x + 66, 624, x + 70, 680), Brush(kFlag));
  }
  const float left = x + (bad ? 84 : 67);
  Text(first, RectF(left, 620, x + 1240, 650), 20, kPaper, 0, 600);
  Text(second, RectF(left, 650, x + 1240, 682), 16, kPaper, 0, 400, kTextFont, 0.88f);
}

void Window::DrawPaper(D2D1_RECT_F box) {
  for (int i = 4; i > 0; --i) {
    const float s = static_cast<float>(i) * 4;
    target_->FillRoundedRectangle(RoundedRect(RectF(box.left - s + 7, box.top - s + 11, box.right + s + 7, box.bottom + s + 11), 6 + s, 6 + s),
                                  Brush(0x0B1C10, 0.12f));
  }
  target_->FillRoundedRectangle(RoundedRect(box, 5, 5), Brush(kPaper));
}

void Window::PencilRing(D2D1_RECT_F box, float part, int seed) {
  // Drawn by hand: a loop that doesn't quite meet itself
  const float cx = (box.left + box.right) / 2, cy = (box.top + box.bottom) / 2;
  const float rx = (box.right - box.left) / 2, ry = (box.bottom - box.top) / 2;
  std::vector<D2D1_POINT_2F> points;
  const int count = std::max(2, static_cast<int>(26 * part));
  for (int i = 0; i <= count; ++i) {
    const float turn = -2.2f + static_cast<float>(i) / 26 * 6.95f;
    const float wide = 1 + 0.035f * std::sin(turn * 2 + static_cast<float>(seed)) + 0.05f * static_cast<float>(i) / 26;
    points.push_back(Point2F(cx + std::cos(turn) * rx * wide, cy + std::sin(turn) * ry * wide));
  }
  target_->DrawGeometry(Shape(points, false).Get(), Brush(kPencil, 0.88f), 2.4f);
}

void Window::DrawSettings() {
  const float x = -camera_ * kWidth;
  const auto place = [&](float ground) { return ground + x; };
  const float left = place(kRowLeft - 46), right = place(kValueLeft + kValueWidth + 40), end = kRowTop + kRowStep * kRows;
  DrawPaper(RectF(left, 104, right, 676));
  Text(L"Settings", RectF(place(kRowLeft), 122, right, 178), 38, kInk, 0, 700, kTitleFont);
  target_->FillRectangle(RectF(left, kRowTop - 3, right, kRowTop), Brush(kInk));
  for (int i = 0; i < kRows; ++i) {
    const Row& row = rows_[i];
    const float top = kRowTop + static_cast<float>(i) * kRowStep, middle = top + kRowStep / 2;
    if (i % 2 == 0) {
      target_->FillRectangle(RectF(left, top, right, top + kRowStep), Brush(0xDDE6CB, 0.75f));
    }
    target_->FillRectangle(RectF(left, top + kRowStep - 1, right, top + kRowStep), Brush(kInk, 0.35f));
    if (i == row_ && by_key_) {  // a little flag marks the row the keys change
      const float f = place(kRowLeft) - 26;
      target_->DrawLine(Point2F(f, middle - 14), Point2F(f, middle + 14), Brush(kInk), 2);
      ComPtr<ID2D1PathGeometry> flag;
      ComPtr<ID2D1GeometrySink> sink;
      d2d_->CreatePathGeometry(&flag);
      flag->Open(&sink);
      sink->BeginFigure(Point2F(f + 1, middle - 14), D2D1_FIGURE_BEGIN_FILLED);
      sink->AddLine(Point2F(f + 16, middle - 8));
      sink->AddLine(Point2F(f + 1, middle - 2));
      sink->EndFigure(D2D1_FIGURE_END_CLOSED);
      sink->Close();
      target_->FillGeometry(flag.Get(), Brush(kFlag));
    }
    Text(row.name, RectF(place(kRowLeft), top, place(kValueLeft), top + kRowStep), 20, kInk, 0, 600);
    if (i == kVolume) {
      const float from = place(kValueLeft) + 14, to = place(kValueLeft + kValueWidth) - 84;
      const float knob = from + (to - from) * static_cast<float>(row.value) / 100;
      target_->DrawLine(Point2F(from, middle), Point2F(to, middle), Brush(kInk, 0.4f), 2);
      for (int k = 0; k <= 10; ++k) {
        const float at = from + (to - from) * static_cast<float>(k) / 10;
        target_->DrawLine(Point2F(at, middle - (k % 5 ? 5 : 9)), Point2F(at, middle + (k % 5 ? 5 : 9)), Brush(kInk, 0.4f), 1.5f);
      }
      target_->DrawLine(Point2F(from, middle), Point2F(knob, middle), Brush(kPencil), 4);
      target_->FillEllipse(Ellipse(Point2F(knob + 2.5f, middle + 3), 13, 13), Brush(kInk, 0.35f));
      target_->FillEllipse(Ellipse(Point2F(knob, middle), 12.5f, 12.5f), Brush(0xFFFFFF));
      target_->DrawEllipse(Ellipse(Point2F(knob, middle), 12.5f, 12.5f), Brush(hover_row_ == kVolume || dragging_ ? kFlag : kPencil), 2);
      Text(std::to_wstring(row.value) + L"%", RectF(to, top, place(kValueLeft + kValueWidth), top + kRowStep), 18, kInk, 2, 600);
      continue;
    }
    const float width = kValueWidth / static_cast<float>(row.choices.size());
    for (int c = 0; c < static_cast<int>(row.choices.size()); ++c) {
      const float from = place(kValueLeft) + width * static_cast<float>(c);
      const bool chosen = c == row.value, hot = hover_row_ == i && hover_choice_ == c;
      if (hot && !chosen) {
        target_->FillRoundedRectangle(RoundedRect(RectF(from + 6, top + 9, from + width - 6, top + kRowStep - 10), 6, 6), Brush(0xFFFFFF, 0.85f));
      }
      Text(row.choices[c], RectF(from, top, from + width, top + kRowStep - 2), 18, kInk, 1, chosen ? 700 : 400);
      if (chosen) {
        const float part = i == ring_row_ && motion_ ? static_cast<float>(std::clamp((Now() - ring_since_) / 0.28, 0.0, 1.0)) : 1;
        const float half = 26 + static_cast<float>(row.choices[c].size()) * 5.6f, centre = from + width / 2;
        PencilRing(RectF(centre - half, top + 9, centre + half, top + kRowStep - 11), part, i * 3 + c);
      }
    }
  }
  std::wstring note;
  if (message_.starts_with(L"The settings")) {
    note = message_;
  } else if (rows_[kDetail].value) {
    note = L"1440p is sharper and needs a strong graphics card. If the game stutters, choose 720p.";
  } else {
    note = L"720p is what the console draws. 1440p is sharper.";
  }
  Text(note, RectF(place(kRowLeft), end + 14, right, end + 42), 16, kInk, 0, 400);
  Text(L"Changes are saved at once and count from the next start of the game.", RectF(place(kRowLeft), end + 40, right, end + 68), 16, kInk, 0, 400, kTextFont, 0.8f);
}

void Window::DrawControls() {
  const float x = (kControls - camera_) * kWidth;
  const float left = x + 140, right = x + 1140, use = left + 46, keys = left + 500, pad = left + 706;
  DrawPaper(RectF(left, 92, right, 692));
  Text(L"Controls", RectF(use, 104, keys, 160), 38, kInk, 0, 700, kTitleFont);
  Text(L"Keyboard", RectF(keys, 124, pad, 160), 16, kInk, 0, 600);
  Text(L"Controller", RectF(pad, 124, right, 160), 16, kInk, 0, 600);
  float y = 166;
  target_->FillRectangle(RectF(left, y - 3, right, y), Brush(kInk));
  constexpr float kStep = 37;
  int line = 0;
  for (const Binding& binding : kBindings) {
    if (line++ % 2 == 0) {
      target_->FillRectangle(RectF(left, y, right, y + kStep), Brush(0xDDE6CB, 0.75f));
    }
    Text(binding.use, RectF(use, y, keys, y + kStep), 17, kInk, 0, 600);
    Text(binding.keys, RectF(keys, y, pad, y + kStep), 17, kInk, 0, 400);
    Text(binding.pad, RectF(pad, y, right, y + kStep), 17, kInk, 0, 400);
    y += kStep;
  }
  target_->FillRectangle(RectF(left, y, right, y + 2), Brush(kInk));
  Text(L"Leave the game, back to this launcher", RectF(use, y + 4, keys, y + 42), 17, kFlag, 0, 700);
  Text(L"Esc", RectF(keys, y + 4, pad, y + 42), 17, kFlag, 0, 700);
  Text(L"The swing can move to the right stick in the game's Gameplay Settings.", RectF(use, y + 38, right, y + 66), 15, kInk, 0, 400, kTextFont, 0.85f);
}

void Window::DrawOnline() {
  const float x = (kOnline - camera_) * kWidth;
  const float left = x + 166, right = x + 1114, text = x + 212, end = right - 46;
  DrawPaper(RectF(left, 104, right, 664));
  Text(L"Online", RectF(text, 122, right, 178), 38, kInk, 0, 700, kTitleFont);
  target_->FillRectangle(RectF(left, 187, right, 190), Brush(kInk));

  std::wstring title, note;
  bool bad = false;
  char buffer[256] = "";
  ld_explain(buffer, sizeof(buffer));
  const std::wstring why(buffer, buffer + std::strlen(buffer));
  switch (ld_state()) {
    case LD_UNLINKED:
      title = L"You are not signed in";
      note = why.empty() ? L"You sign in once on this PC, in your browser." : why;
      bad = !why.empty();
      break;
    case LD_BROWSER:
      title = L"Go on in your browser";
      note = L"Discord asks whether you agree. Then come back here.";
      break;
    case LD_LINKING:
      title = L"Signing in";
      note = L"The server checks your account with Discord.";
      break;
    case LD_LINKED:
      title = L"Signed in as " + std::wstring(player_.begin(), player_.end());
      note = L"The game goes online by itself when you start it.";
      break;
    case LD_NAMES:
      title = L"Nobody can sign in right now";
      note = L"The server has its Discord sign-in switched off.";
      bad = true;
      break;
    case LD_FAILED:
      title = L"The server cannot be reached";
      note = why;
      bad = true;
      break;
    default:
      title = L"Asking the server";
      break;
  }
  Text(title, RectF(text, 210, end, 262), 28, kInk, 0, 700);
  Text(note, RectF(text, 264, end, 316), 18, bad ? kFlag : kInk, 0, bad ? 600 : 400);
  const std::vector<Button> buttons = Buttons();
  for (int i = 0; i < static_cast<int>(buttons.size()); ++i) {
    D2D1_RECT_F box = ButtonBox(i);
    box.left += x;
    box.right += x;
    const bool hot = hover_button_ == i, main = i == 0 && ld_state() != LD_LINKED;
    target_->FillRoundedRectangle(RoundedRect(box, 8, 8), Brush(main ? (hot ? 0x4B5BB0 : kPencil) : 0xFFFFFF, main || hot ? 1.0f : 0.6f));
    target_->DrawRoundedRectangle(RoundedRect(box, 8, 8), Brush(kPencil), 2);
    Text(buttons[i].text, box, 19, main ? 0xFFFFFF : kInk, 1, 600);
    if (by_key_ && button_ == i) {
      PencilRing(RectF(box.left - 12, box.top - 9, box.right + 12, box.bottom + 9), 1, i);
    }
  }

  target_->FillRectangle(RectF(left, 424, right, 425), Brush(kInk, 0.35f));
  static constexpr const wchar_t* kNotes[] = {
      L"One Discord account is one player: your name and friends are the same as in ESPN NFL 2K5 and ESPN NHL 2K5.",
      L"Signed in, the game connects to a server that stands in for Xbox Live and for EA.",
      L"Matches against others, country clubs, connected tournaments and leaderboards are not there yet.",
      L"Without an account everything else in the game works as before.",
  };
  float y = 438;
  for (const wchar_t* line : kNotes) {
    target_->FillEllipse(Ellipse(Point2F(text + 5, y + 25), 4, 4), Brush(kPencil));
    Text(line, RectF(text + 24, y, end, y + 50), 16.5f, kInk, 0, 400);
    y += 52;
  }
}
