#pragma once
#include <DirectXMath.h>
#include <array>
#include <algorithm>
#include <cmath>

struct FloatingBody { DirectX::XMFLOAT4 position, rotation, velocity, angularVelocity; };
struct FloatParameters { DirectX::XMFLOAT4 halfExtentMass, densityMode; };
struct WaterSample { float height, verticalVelocity, slopeX, slopeZ; };
static_assert(sizeof(FloatingBody) == 64 && sizeof(FloatParameters) == 32 && sizeof(WaterSample) == 16);

// CPU-only rigid-body integration. Surface queries are supplied separately, and
// neither this solver nor its probe count depends on the visual mesh vertices.
namespace Buoyancy
{
    constexpr unsigned ProbeCount = 8;
    using Samples = std::array<WaterSample, ProbeCount>;
    using Positions = std::array<DirectX::XMFLOAT4, ProbeCount>;

    inline DirectX::XMVECTOR LocalProbe(unsigned i, const FloatParameters& config)
    {
        return DirectX::XMVectorSet((i & 1 ? 0.5f : -0.5f) * config.halfExtentMass.x,
            -config.halfExtentMass.y - config.densityMode.z,
            (-0.75f + 0.5f * (i / 2)) * config.halfExtentMass.z, 0);
    }

    inline Positions ProbePositions(const FloatingBody& body, const FloatParameters& config)
    {
        Positions result{};
        auto q = DirectX::XMLoadFloat4(&body.rotation), position = DirectX::XMLoadFloat4(&body.position);
        for (unsigned i = 0; i < ProbeCount; ++i)
            DirectX::XMStoreFloat4(&result[i], position + DirectX::XMVector3Rotate(LocalProbe(i, config), q));
        return result;
    }

    inline float Smooth(float a, float b, float x)
    {
        float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }

    inline void Step(FloatingBody& body, const FloatParameters& config, const Samples& samples,
        float dt, DirectX::XMFLOAT2 current = {})
    {
        using namespace DirectX;
        const auto half = config.halfExtentMass;
        float mass = half.w, height = 2 * half.y, area = 4 * half.x * half.z / ProbeCount;
        XMVECTOR q = XMLoadFloat4(&body.rotation), velocity = XMLoadFloat4(&body.velocity);
        XMVECTOR angular = XMLoadFloat4(&body.angularVelocity), position = XMLoadFloat4(&body.position);
        XMVECTOR force = XMVectorSet(0, -mass * 9.81f, 0, 0), torque = XMVectorZero();
        float columnUp = XMVectorGetY(XMVector3Rotate(XMVectorSet(0, 1, 0, 0), q));
        float wetFraction = 0;
        for (unsigned i = 0; i < ProbeCount; ++i) {
            XMVECTOR local = LocalProbe(i, config), arm = XMVector3Rotate(local, q);
            float bottom = XMVectorGetY(position + arm);
            float divisor = columnUp >= 0 ? std::max(columnUp, 0.02f) : std::min(columnUp, -0.02f);
            float intersection = std::clamp((samples[i].height - bottom) / divisor, 0.0f, height);
            float depth = columnUp >= 0 ? intersection : height - intersection;
            float center = columnUp >= 0 ? intersection * 0.5f : (intersection + height) * 0.5f;
            if (std::abs(columnUp) < 0.02f) {
                depth = height * Smooth(-0.05f, 0.05f, samples[i].height - bottom - columnUp * height * 0.5f);
                center = height * 0.5f;
            }
            float wet = depth / height;
            float pointVelocity = XMVectorGetY(velocity + XMVector3Cross(angular, arm));
            XMVECTOR lift = XMVectorSet(0, config.densityMode.x * 9.81f * area * depth, 0, 0);
            XMVECTOR drag = XMVectorSet(0, -(pointVelocity - samples[i].verticalVelocity) * mass * (3.2f / ProbeCount) * wet, 0, 0);
            XMVECTOR centerArm = XMVector3Rotate(local + XMVectorSet(0, center, 0, 0), q);
            force += lift + drag;
            torque += XMVector3Cross(centerArm, lift) + XMVector3Cross(arm, drag);
            wetFraction += wet / ProbeCount;
        }
        XMVECTOR horizontal = XMVectorSet(XMVectorGetX(velocity) - current.x, 0, XMVectorGetZ(velocity) - current.y, 0);
        force -= horizontal * (mass * wetFraction * 0.55f);
        velocity = (velocity + force * (dt / mass)) * std::exp(-dt * 0.02f);
        position += velocity * dt;
        float offset2 = config.densityMode.z * config.densityMode.z;
        XMVECTOR inertia = XMVectorSet(mass * ((half.y * half.y + half.z * half.z) / 3 + offset2),
            mass * (half.x * half.x + half.z * half.z) / 3,
            mass * ((half.x * half.x + half.y * half.y) / 3 + offset2), 1);
        XMVECTOR localTorque = XMVector3Rotate(torque, XMQuaternionConjugate(q));
        angular += XMVector3Rotate(localTorque / inertia, q) * dt;
        angular *= std::exp(-dt * (0.3f + wetFraction * 1.4f));
        // DirectXMath Multiply(a,b) computes b*a, so this yields omega*q.
        XMVECTOR omega = XMVectorSetW(angular, 0);
        q = XMQuaternionNormalize(q + XMQuaternionMultiply(q, omega) * (0.5f * dt));
        XMStoreFloat4(&body.position, XMVectorSetW(position, wetFraction));
        XMStoreFloat4(&body.rotation, q);
        XMStoreFloat4(&body.velocity, XMVectorSetW(velocity, 0));
        XMStoreFloat4(&body.angularVelocity, XMVectorSetW(angular, 0));
    }
}
