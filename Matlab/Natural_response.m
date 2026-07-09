clc;
clear;
close all;
%% 

%% Parameters
I_eff = 2;
m3 = 5;

%% Transfer functions
s = tf('s');

G1 = 1/(I_eff*s^2);   % rotational
G2 = 1/(m3*s^2);      % translational

%% Poles and zeros
disp('==== ROTATIONAL SYSTEM ====');
pole(G1)
zero(G1)

disp('==== TRANSLATIONAL SYSTEM ====');
pole(G2)
zero(G2)

%% Plot pole-zero maps
figure;
pzmap(G1);
grid on;
title('Pole-Zero Map: Rotational System');

figure;
pzmap(G2);
grid on;
title('Pole-Zero Map: Translational System');

%% Step response (to visualize instability)
figure;
step(G1);
title('Step Response - Rotation');

figure;
step(G2);
title('Step Response - Translation');