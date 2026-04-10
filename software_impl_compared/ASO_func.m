%--------------------------------------------------------------------------
% GSA code v1.0.
% Developed in MATLAB R2011b
% The code is based on the following papers.
% W. Zhao, L. Wang and Z. Zhang, Atom search optimization and its 
% application to solve a hydrogeologic parameter estimation problem, 
% Knowledge-Based Systems,2019, 163:283-304, https://doi.org/10.1016/j.knosys.2018.08.030.
%
% W. Zhao, L. Wang and Z. Zhang, A novel atom search optimization for 
% dispersion coefficient estimation in groundwater, Future Generation 
% Computer Systems,2019,91:601-610, https://doi.org/10.1016/j.future.2018.05.037.
%--------------------------------------------------------------------------
% Atom Search Optimization.
% function [X_Best,Fit_XBest,Functon_Best]=ASO(alpha,beta,Fun_Index,Atom_Num,Max_Iteration)
function [X_Best,Fit_XBest]= ASO_func(fhd,Dimension,Atom_Num,Max_Gen,VRmin,VRmax,varargin)
% Dim: Dimension of search space.
% Atom_Pop: Population (position) of atoms.
% Atom_V:  Velocity of atoms.
% Acc: Acceleration of atoms.
% M: Mass of atoms. 
% Atom_Num: Number of atom population.
% Fitness: Fitness of atoms.
% Max_Iteration: Maximum of iterations.
% X_Best: Best solution (position) found so far. 
% Fit_XBest: Best result corresponding to X_Best. 
% Functon_Best: The fitness over iterations. 
% Low: The low bound of search space.
% Up: The up bound of search space.
% alpha: Depth weight.
% beta: Multiplier weight

alpha=50;
beta=0.2;
Iteration=1;
%    [Low,Up,Dim]=Test_Functions_Range(Fun_Index); 

Low = VRmin;
Up = VRmax;
Dim = Dimension;
% Randomly initialize positions and velocities of atoms.
if size(Up,2)==1
    Atom_Pop=rand(Atom_Num,Dim).*(Up-Low)+Low;
    Atom_V=rand(Atom_Num,Dim).*(Up-Low)+Low;
end

if size(Up,2)>1
for i=1:Dim
   Atom_Pop(:,i)=rand(Atom_Num,1).*(Up(i)-Low(i))+Low(i);
   Atom_V(:,i)=rand(Atom_Num,1).*(Up(i)-Low(i))+Low(i);
end
end

% Compute function fitness of atoms.
for i=1:Atom_Num
%        Fitness(i)=Test_Functions(Atom_Pop(i,:),Fun_Index,Dim);
    [Fitness(i),IND] = min(feval(fhd,Atom_Pop(i,:)',varargin{:}));
end
Functon_Best=zeros(Max_Gen,1);
[Max_Fitness,Index]=min(Fitness);
Functon_Best(1)=Fitness(Index);
X_Best=Atom_Pop(Index,:);
     

% Calculate acceleration.
Atom_Acc=Acceleration(Atom_Pop,Fitness,Iteration,Max_Gen,Dim,Atom_Num,X_Best,alpha,beta);
count = 1;

value_ASO(count) = Max_Fitness;
% Iteration
for Iteration=2:Max_Gen 
    count = count + 1;
    Functon_Best(Iteration)=Functon_Best(Iteration-1);
    Atom_V=rand(Atom_Num,Dim).*Atom_V+Atom_Acc;
    Atom_Pop=Atom_Pop+Atom_V;     


     for i=1:Atom_Num
   % Relocate atom out of range.  
       TU= Atom_Pop(i,:)>Up;
       TL= Atom_Pop(i,:)<Low;
       Atom_Pop(i,:)=(Atom_Pop(i,:).*(~(TU+TL)))+((rand(1,Dim).*(Up-Low)+Low).*(TU+TL));
       %evaluate atom. 
%            Fitness(i)=Test_Functions(Atom_Pop(i,:),Fun_Index,Dim);
       [Fitness(i),IND] = min(feval(fhd,Atom_Pop(i,:)',varargin{:}));
     end
    [Max_Fitness,Index]=min(Fitness);      

    if Max_Fitness<Functon_Best(Iteration)
         Functon_Best(Iteration)=Max_Fitness;
         X_Best=Atom_Pop(Index,:);
      else
        r=fix(rand*Atom_Num)+1;
         Atom_Pop(r,:)=X_Best;
    end

  % Calculate acceleration.
   Atom_Acc=Acceleration(Atom_Pop,Fitness,Iteration,Max_Gen,Dim,Atom_Num,X_Best,alpha,beta);
   value_ASO(count) = Functon_Best(Iteration);
end
Fit_XBest=Functon_Best(Iteration); 

disp(strcat('cfo_value_ASO : Total number of iterations=',num2str(count)));
save('ASO.mat','value_ASO');

function Acc=Acceleration(Atom_Pop,Fitness,Iteration,Max_Iteration,Dim,Atom_Num,X_Best,alpha,beta)
%Calculate mass 
  M=exp(-(Fitness-max(Fitness))./(max(Fitness)-min(Fitness)));
  M=M./sum(M);  
  
 
    G=exp(-20*Iteration/Max_Iteration); 
    Kbest=Atom_Num-(Atom_Num-2)*(Iteration/Max_Iteration)^0.5;
    Kbest=floor(Kbest)+1;
    [Des_M Index_M]=sort(M,'descend');
 
 for i=1:Atom_Num       
     E(i,:)=zeros(1,Dim);   
   MK(1,:)=sum(Atom_Pop(Index_M(1:Kbest),:),1)/Kbest;
   Distance=norm(Atom_Pop(i,:)-MK(1,:),2);   
     for ii=1:Kbest
                  j=Index_M(ii);       
                   %Calculate LJ-potential
                  Potential=LJPotential(Atom_Pop(i,:),Atom_Pop(j,:),Iteration,Max_Iteration,Distance);                   
                  E(i,:)=E(i,:)+rand(1,Dim)*Potential.*((Atom_Pop(j,:)-Atom_Pop(i,:))/(norm(Atom_Pop(i,:)-Atom_Pop(j,:))+eps));             
     end

        E(i,:)=alpha*E(i,:)+beta*(X_Best-Atom_Pop(i,:));
        %calculate acceleration
     a(i,:)=E(i,:)./M(i); 
 end
Acc=a.*G;

function Potential=LJPotential(Atom1,Atom2,Iteration,Max_Iteration,s)
 %Calculate LJ-potential
r=norm(Atom1-Atom2,2);  
c=(1-(Iteration-1)/Max_Iteration).^3;  
%g0=1.1;
%u=2.4;
rsmin=1.1+0.1*sin(Iteration/Max_Iteration*pi/2);
rsmax=1.24;

if r/s<rsmin
    rs=rsmin;
else
    if  r/s>rsmax
        rs=rsmax;  
    else
        rs=r/s;
    end
end           
 
Potential=c*(12*(-rs)^(-13)-6*(-rs)^(-7)); 




