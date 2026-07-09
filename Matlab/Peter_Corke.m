%% ----------------- 1-DOF Vertical Biscuit Tray System (7-Structure) -----------------
clc; clear; close all;

%% ----------------- Kinematic Model (Minimal DH) -----------------
% We model only 1 DOF: vertical prismatic motion
% DH is used only as mathematical placeholder

L(1) = Link([0 0 0 0 1], 'standard');   % prismatic joint
L(1).qlim = [0 1];                      % vertical travel range (m)

robot = SerialLink(L, 'name', 'Biscuit_7Structure_System');

%% ----------------- Joint Variable -----------------
q = 0.4;   % vertical displacement (m)

%% ----------------- Forward Kinematics -----------------
T = robot.fkine(q);

disp('Homogeneous Transform (Toolbox frame):');
disp(T);

%% ----------------- Physical Interpretation -----------------
% REAL WORLD coordinates (Y-axis vertical motion)

x = 0;
y = q;
z = 0;

disp('Physical Position [x y z]:');
disp([x y z]);

%% ----------------- 7-Structure Geometry Definition -----------------
% We build the rigid "7 shape" manually (this is NOT DH)

figure;
hold on; grid on;
title('7-Structure Biscuit Tray System');
xlabel('X'); ylabel('Y'); zlabel('Z');

axis equal;
view(45,30);

% Base structure
plot3([-0.1 0.1], [0 0], [0 0], 'k', 'LineWidth', 3);
plot3([0 0], [0 0], [0 0.2], 'k', 'LineWidth', 3);

% Vertical slider position
y = q;

% Vertical column (moving part)
plot3([0 0], [0 y], [0.2 0.2], 'b', 'LineWidth', 4);

% Top horizontal arm (forms "7")
plot3([0 0.35], [y y], [0.2 0.2], 'b', 'LineWidth', 4);

% Inner reinforcement beam
plot3([0 0.25], [y y], [0.1 0.1], 'r', 'LineWidth', 3);

%% ----------------- Trajectory Generation (Quintic) -----------------
t_f = 5; dt = 0.05;
t = 0:dt:t_f;

q_start = 0;
q_end = 0.8;

q_traj = zeros(size(t));
qd = zeros(size(t));
qdd = zeros(size(t));

for i = 1:length(t)

    ti = t(i);

    % Quintic polynomial coefficients
    a0 = q_start;
    a1 = 0;
    a2 = 0;
    a3 = 10*(q_end-q_start)/t_f^3;
    a4 = -15*(q_end-q_start)/t_f^4;
    a5 = 6*(q_end-q_start)/t_f^5;

    % position
    q_traj(i) = a0 + a3*ti^3 + a4*ti^4 + a5*ti^5;

    % velocity
    qd(i) = 3*a3*ti^2 + 4*a4*ti^3 + 5*a5*ti^4;

    % acceleration
    qdd(i) = 6*a3*ti + 12*a4*ti^2 + 20*a5*ti^3;
end

%% ----------------- Plot Trajectory -----------------
figure;

subplot(3,1,1);
plot(t, q_traj, 'LineWidth', 2);
ylabel('Position (m)');
title('Vertical Motion Profile');

subplot(3,1,2);
plot(t, qd, 'LineWidth', 2);
ylabel('Velocity (m/s)');

subplot(3,1,3);
plot(t, qdd, 'LineWidth', 2);
ylabel('Acceleration (m/s^2)');
xlabel('Time (s)');

%% ----------------- Animation -----------------
figure;
title('7-Structure Motion Animation');

for i = 1:5:length(t)

    clf;
    hold on; grid on;
    axis equal;
    view(45,30);

    y = q_traj(i);

    % Base
    plot3([-0.1 0.1], [0 0], [0 0], 'k', 'LineWidth', 3);
    plot3([0 0], [0 0], [0 0.2], 'k', 'LineWidth', 3);

    % Vertical column
    plot3([0 0], [0 y], [0.2 0.2], 'b', 'LineWidth', 4);

    % Top "7 arm"
    plot3([0 0.35], [y y], [0.2 0.2], 'b', 'LineWidth', 4);

    % Inner beam
    plot3([0 0.25], [y y], [0.1 0.1], 'r', 'LineWidth', 3);

    axis([-0.5 0.5 0 1 0 0.5]);

    drawnow;
end

disp('Simulation complete.');